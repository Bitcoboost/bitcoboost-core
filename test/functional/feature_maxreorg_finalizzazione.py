#!/usr/bin/env python3
# Copyright (c) 2026 BitcoBoost developers
# Distributed under the MIT software license, see the accompanying
# file COPYING or http://www.opensource.org/licenses/mit-license.php.
"""[1.3.0] Ritardo di finalizzazione del limite ai riordini (nMaxReorgDepth = 10, -finalizationdelay=600).

Il caso grave: un nodo rimasto indietro (spento, lento) che riceve PER PRIMO un ramo corto dell'attaccante
non deve restare intrappolato su quel ramo. Prove che possono fallire:
 A. trappola evitata: n0 spento a 20; n1 (onesto) arriva a 35, n2 (attaccante) a 32 su un altro ramo; n0 riparte collegato SOLO a n2 e
    arriva a 32; poi vede n1: la catena onesta biforca 12 sotto la sua punta, ma niente e' finalizzato (nodo acceso da poco, blocchi
    appena arrivati) -> n0 DEVE passare a 35. Con la regola «N sotto la punta» di prima sarebbe restato a 32 (trappola);
 B. finalizzazione: passati 3000 s (mocktime) e arrivato un blocco nuovo, il blocco 26 e' finalizzato su n0; n2 costruisce da 25 un ramo
    con piu' lavoro -> n0 lo RIFIUTA, resta su 36, il ramo e' invalid in getchaintips;
 C. riavvio: il finalizzato (26) e' RIPRISTINATO dal disco e max_reorg_depth_active e' True da subito; il ramo marcato resta
    invalido e n0 resta a 36; dopo altri 1400 s e un blocco nuovo finalizza il 27.
(Orologio simulato con margini larghi, t0+3000 e t0+4400: l'ora di avvio dei nodi e' REALE, e il test non deve dipendere dalla macchina.)
"""
import time

from test_framework.test_framework import BitcoinTestFramework
from test_framework.util import assert_equal

ARGS = ["-maxreorgdepthheight=1", "-finalizationdelay=600"]


class MaxReorgFinalizationTest(BitcoinTestFramework):
    def set_test_params(self):
        self.num_nodes = 3
        self.setup_clean_chain = True
        self.extra_args = [ARGS, ARGS, ARGS]

    def setup_network(self):
        self.setup_nodes()
        self.connect_nodes(0, 1)
        self.connect_nodes(1, 2)
        self.connect_nodes(0, 2)
        self.sync_all()

    def orologio(self, t):
        for n in self.nodes:
            if n.running:
                n.setmocktime(t)

    def run_test(self):
        n0, n1, n2 = self.nodes
        t0 = int(time.time())
        self.orologio(t0)
        self.generate(n1, 20)
        assert_equal(n0.getblockcount(), 20)
        info = n0.getblockchaininfo()
        assert_equal(info["max_reorg_depth_active"], False)        # nodo acceso da meno di 600 s: niente finalizzazione
        assert_equal(info["max_reorg_finalized_height"], -1)
        assert_equal(info["max_reorg_depth"], 10)       # parametri in vigore a questa altezza, ma niente ancora finalizzato

        self.log.info("A. nodo rimasto indietro che riceve per primo il ramo dell'attaccante: non resta intrappolato")
        self.stop_node(0)
        self.disconnect_nodes(1, 2)
        self.generate(n1, 15, sync_fun=self.no_op)   # onesto: 35
        self.generate(n2, 12, sync_fun=self.no_op)   # attaccante: 32, biforcazione a 20
        tip_onesto = n1.getbestblockhash()
        tip_attacco = n2.getbestblockhash()
        self.start_node(0, extra_args=ARGS)
        n0.setmocktime(t0)
        self.connect_nodes(0, 2)
        self.sync_blocks([n0, n2])
        assert_equal(n0.getblockcount(), 32)
        assert_equal(n0.getbestblockhash(), tip_attacco)
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_height"], -1)
        self.connect_nodes(0, 1)
        self.sync_blocks([n0, n1])                      # la catena onesta biforca 12 sotto la punta di n0: con la regola vecchia era rifiutata
        assert_equal(n0.getblockcount(), 35)
        assert_equal(n0.getbestblockhash(), tip_onesto)
        self.connect_nodes(1, 2)
        self.sync_blocks()                               # anche n2 (acceso da poco) passa alla catena onesta
        assert_equal(n2.getbestblockhash(), tip_onesto)

        self.log.info("B. passato il ritardo, il blocco 26 e' finalizzato: un ramo che biforca a 25 viene rifiutato")
        self.orologio(t0 + 3000)
        self.generate(n1, 1)                             # 36: all'arrivo della nuova punta si finalizza 36 - 10 = 26
        self.sync_all()
        assert_equal(n0.getblockchaininfo()["max_reorg_depth_active"], True)
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_height"], 26)
        assert_equal(n0.getblockchaininfo()["max_reorg_finalization_delay"], 600)
        n0.gettxoutsetinfo()                             # forza la scrittura dello stato: il finalizzato va su disco con lui
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_saved_height"], 26)
        tip_36 = n0.getbestblockhash()
        self.disconnect_nodes(0, 2)
        self.disconnect_nodes(1, 2)
        n2.invalidateblock(n2.getblockhash(26))          # n2 torna a 25 e costruisce da li' (il suo finalizzato arretra a 25)
        assert_equal(n2.getblockcount(), 25)
        self.generate(n2, 15, sync_fun=self.no_op)       # 40: piu' lavoro, biforcazione a 25 (sotto il finalizzato 26 di n0 e n1)
        tip_ramo = n2.getbestblockhash()
        with n0.assert_debug_log(expected_msgs=["DEEP REORG REFUSED"], timeout=60):
            self.connect_nodes(0, 2)
            self.wait_until(lambda: any(t["status"] == "invalid" and t["hash"] == tip_ramo for t in n0.getchaintips()), timeout=60)
        assert_equal(n0.getblockcount(), 36)
        assert_equal(n0.getbestblockhash(), tip_36)
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_height"], 26)

        self.log.info("C. riavvio: il finalizzato e' ripristinato dal disco, il ramo marcato resta invalido")
        self.restart_node(0, extra_args=ARGS)
        n0.setmocktime(t0 + 3000)
        assert_equal(n0.getblockcount(), 36)
        assert_equal(n0.getbestblockhash(), tip_36)
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_height"], 26)   # ripristinato dal disco: protetto da subito
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_saved_height"], 26)
        assert_equal(n0.getblockchaininfo()["max_reorg_depth_active"], True)      # esiste un finalizzato (ripristinato): la regola e' in vigore
        assert any(t["status"] == "invalid" and t["hash"] == tip_ramo for t in n0.getchaintips())
        self.connect_nodes(0, 1)
        self.orologio(t0 + 4400)
        self.generate(n1, 1, sync_fun=lambda: self.sync_blocks([n0, n1]))   # 37: su n0 il nodo e' «acceso» da >600 s (mocktime) e i blocchi dal disco sono vecchi
        assert_equal(n0.getblockcount(), 37)
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_height"], 27)


if __name__ == '__main__':
    MaxReorgFinalizationTest().main()
