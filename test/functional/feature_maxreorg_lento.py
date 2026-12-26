#!/usr/bin/env python3
# Copyright (c) 2026 BitcoBoost developers
# Distributed under the MIT software license, see the accompanying
# file COPYING or http://www.opensource.org/licenses/mit-license.php.
"""[1.3.0] Il cuore del ritardo di finalizzazione: l'eta' di un blocco parte dal suo COLLEGAMENTO alla catena attiva.

Nei test precedenti nessuna prova falliva se l'ora di collegamento non veniva segnata (tutti i
blocchi erano «vecchi» o decideva l'attesa dopo l'avvio). Qui il nodo n0 e' acceso da piu' di D (orologio simulato oltre avvio + D), quindi
decide SOLO l'eta' dei blocchi. Prove che possono fallire:
 A. nodo lento: n0 (acceso da piu' di D) isolato con l'attaccante n2 riceve 12 blocchi appena minati: il finalizzato DEVE fermarsi al
    blocco 20 (ultimo blocco vecchio), NON salire a punta-10 sul ramo dell'attaccante; dopo D/2 e un altro blocco, ancora 20; quando arriva
    la catena onesta (biforcazione a 20 = il finalizzato) n0 DEVE passarci. Senza l'ora di collegamento il finalizzato sarebbe 23 e la
    catena onesta verrebbe rifiutata (trappola);
 B. annuncio anticipato: n2 consegna a n0 solo le INTESTAZIONI di 12 blocchi (submitheader), si aspetta piu' di D, poi arrivano i blocchi:
    il finalizzato DEVE restare a 37 (i blocchi sono appena collegati), non salire a 39 come farebbe misurando dall'intestazione; la catena
    onesta piu' lunga che biforca a 37 DEVE vincere.
"""
import time

from test_framework.test_framework import BitcoinTestFramework
from test_framework.util import assert_equal

ARGS = ["-maxreorgdepthheight=1", "-finalizationdelay=600"]


class MaxReorgSlowNodeTest(BitcoinTestFramework):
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
            n.setmocktime(t)

    def fin(self, n):
        return n.getblockchaininfo()["max_reorg_finalized_height"]

    def run_test(self):
        n0, n1, n2 = self.nodes
        t0 = int(time.time())
        self.orologio(t0)
        self.generate(n1, 20)                      # blocchi 1-20 collegati a t0
        self.orologio(t0 + 3000)                   # tutti i nodi sono «accesi» da piu' di D (avvio reale ~t0) e i blocchi 1-20 sono vecchi
        self.generate(n1, 1)                       # 21: su tutti si finalizza 21 - 10 = 11
        assert_equal(self.fin(n0), 11)
        assert_equal(n0.getblockchaininfo()["max_reorg_depth_active"], True)

        self.log.info("A. nodo lento: i blocchi appena ricevuti dall'attaccante non si finalizzano")
        self.disconnect_nodes(0, 1)
        self.disconnect_nodes(1, 2)
        self.generate(n2, 12, sync_fun=lambda: self.sync_blocks([n0, n2]))   # attaccante: 22-33, collegati su n0 a t0+3000
        assert_equal(n0.getblockcount(), 33)
        assert_equal(self.fin(n0), 20)             # candidato 23, 22, 21 troppo giovani -> 20 (collegato a t0): NON 23
        self.orologio(t0 + 3300)                   # D/2 dopo: ancora giovani
        self.generate(n2, 1, sync_fun=lambda: self.sync_blocks([n0, n2]))    # 34
        assert_equal(self.fin(n0), 20)
        self.generate(n1, 16, sync_fun=self.no_op) # onesto: 22-37, biforcazione al 21 (ultimo blocco comune), sopra il finalizzato 20 di n0
        tip_onesto = n1.getbestblockhash()
        self.connect_nodes(0, 1)
        self.sync_blocks([n0, n1])
        assert_equal(n0.getblockcount(), 37)
        assert_equal(n0.getbestblockhash(), tip_onesto)
        self.connect_nodes(1, 2)
        self.sync_all()                            # anche n2 (i suoi blocchi erano giovani) passa alla catena onesta
        assert_equal(n2.getbestblockhash(), tip_onesto)

        self.log.info("B. annuncio anticipato: le intestazioni arrivano prima, i blocchi dopo D: conta il collegamento")
        self.disconnect_nodes(0, 2)
        self.disconnect_nodes(1, 2)
        self.generate(n2, 12, sync_fun=self.no_op)  # attaccante: 38-49 su un ramo da 37
        for h in range(38, 50):
            n0.submitheader(n2.getblockheader(n2.getblockhash(h), False))
        assert_equal(n0.getblockchaininfo()["headers"], 49)
        assert_equal(n0.getblockcount(), 37)
        self.orologio(t0 + 4000)                   # 700 s dopo: le intestazioni sono «vecchie», ma non sono mai state collegate
        self.generate(n1, 1, sync_fun=lambda: self.sync_blocks([n0, n1]))    # 38 onesto: su n0 si finalizza 28 (collegato a t0+3300, eta' 700)
        assert_equal(self.fin(n0), 28)
        self.disconnect_nodes(0, 1)                # n1 (onesto) non deve vedere il ramo dell'attaccante: resta a 38
        self.connect_nodes(0, 2)
        self.sync_blocks([n0, n2])                 # arrivano i blocchi 38-49: piu' lavoro, biforcazione a 37 >= 28 -> n0 li adotta...
        assert_equal(n0.getblockcount(), 49)
        assert_equal(self.fin(n0), 37)             # ...ma il finalizzato si ferma a 37: 39-49 sono appena collegati (misurando dall'intestazione sarebbe 39)
        self.disconnect_nodes(0, 2)
        self.generate(n1, 12, sync_fun=self.no_op)  # onesto: 39-50 su 38, biforcazione a 37 = il finalizzato di n0: permesso
        tip_onesto = n1.getbestblockhash()
        assert_equal(n1.getblockcount(), 50)
        self.connect_nodes(0, 1)
        self.sync_blocks([n0, n1])
        assert_equal(n0.getblockcount(), 50)
        assert_equal(n0.getbestblockhash(), tip_onesto)


if __name__ == '__main__':
    MaxReorgSlowNodeTest().main()
