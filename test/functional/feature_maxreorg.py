#!/usr/bin/env python3
# Copyright (c) 2026 BitcoBoost developers
# Distributed under the MIT software license, see the accompanying
# file COPYING or http://www.opensource.org/licenses/mit-license.php.
"""[1.3.0] Limite ai riordini profondi (nMaxReorgDepth = 10 in regtest).

Prove che possono fallire:
 1. biforcazione poco profonda (3 blocchi sotto la punta): il riordino DEVE avvenire;
 2. biforcazione profonda (12 blocchi): il nodo DEVE restare sulla sua catena, scrivere DEEP REORG REFUSED nel registro e mostrare il ramo
    come invalid in getchaintips;
 3. dopo un riavvio il nodo non cambia idea;
 4. con la regola spenta (-maxreorgdepthheight=0) e il ramo riconsiderato, il riordino profondo DEVE avvenire (comportamento di oggi);
 5. confine: biforcazione ESATTAMENTE 10 sotto la punta -> il riordino avviene (10 non e' «piu' di 10»);
 6. confine: biforcazione 11 sotto -> rifiutato; il nodo CONTINUA a minare sul suo ramo e `headers` torna uguale a `blocks`;
 7. passaggio di proposito all'altro ramo con la regola attiva: invalidateblock sul primo blocco del proprio ramo (il finalizzato arretra),
    poi reconsiderblock sul primo blocco dell'altro -> il nodo adotta l'altro ramo;
 8. regola non ancora attiva (-maxreorgdepthheight=1000): max_reorg_depth = 0, nessun finalizzato, riordino profondo permesso.
"""
from test_framework.test_framework import BitcoinTestFramework
from test_framework.util import assert_equal


class MaxReorgDepthTest(BitcoinTestFramework):
    def set_test_params(self):
        self.num_nodes = 2
        self.setup_clean_chain = True
        self.extra_args = [["-maxreorgdepthheight=1", "-finalizationdelay=0"], ["-maxreorgdepthheight=1", "-finalizationdelay=0"]]

    def run_test(self):
        n0, n1 = self.nodes
        self.generate(n0, 20)
        assert_equal(n1.getblockcount(), 20)
        info = n0.getblockchaininfo()
        assert_equal(info["max_reorg_depth"], 10)
        assert_equal(info["max_reorg_depth_active"], True)
        assert_equal(info["max_reorg_finalized_height"], 10)   # ritardo 0: finalizzato = punta - 10
        n0.gettxoutsetinfo()                                   # forza la scrittura dello stato su disco: il finalizzato ci va insieme
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_saved_height"], 10)

        self.log.info("1. biforcazione a 3 blocchi: il riordino avviene")
        self.disconnect_nodes(0, 1)
        self.generate(n0, 3, sync_fun=self.no_op)    # n0: 23
        self.generate(n1, 8, sync_fun=self.no_op)    # n1: 28, piu' lavoro
        self.connect_nodes(0, 1)
        self.sync_blocks()
        assert_equal(n0.getblockcount(), 28)
        assert_equal(n0.getbestblockhash(), n1.getbestblockhash())
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_height"], 18)

        self.log.info("2. biforcazione a 12 blocchi: il nodo resta sulla sua catena")
        self.disconnect_nodes(0, 1)
        self.generate(n0, 12, sync_fun=self.no_op)   # n0: 40
        self.generate(n1, 20, sync_fun=self.no_op)   # n1: 48, piu' lavoro, biforcazione a 28 (12 sotto la punta di n0)
        tip_n0 = n0.getbestblockhash()
        tip_n1 = n1.getbestblockhash()
        with n0.assert_debug_log(expected_msgs=["DEEP REORG REFUSED"], timeout=60):
            self.connect_nodes(0, 1)
            self.wait_until(lambda: any(p["synced_headers"] >= 48 for p in n0.getpeerinfo()), timeout=60)
        assert_equal(n0.getblockcount(), 40)
        assert_equal(n0.getbestblockhash(), tip_n0)
        assert_equal(n1.getblockcount(), 48)          # n1 vede solo una catena con meno lavoro: non cambia
        assert_equal(n1.getbestblockhash(), tip_n1)
        tips = n0.getchaintips()
        assert any(t["status"] == "invalid" and t["hash"] == tip_n1 for t in tips), tips

        self.log.info("3. dopo un riavvio il nodo non cambia idea")
        self.restart_node(0, extra_args=["-maxreorgdepthheight=1", "-finalizationdelay=0"])
        self.connect_nodes(0, 1)
        assert_equal(n0.getblockcount(), 40)
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_height"], 30)   # ripristinato dal disco
        assert_equal(n0.getbestblockhash(), tip_n0)

        self.log.info("4. regola spenta + ramo riconsiderato: il riordino profondo avviene (comportamento di oggi)")
        self.restart_node(0, extra_args=["-maxreorgdepthheight=0"])
        self.connect_nodes(0, 1)
        assert_equal(n0.getblockchaininfo()["max_reorg_depth_active"], False)
        assert_equal(n0.getblockchaininfo()["max_reorg_depth"], 0)
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_height"], -1)
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_saved_height"], -1)   # regola spenta: niente ripristinato
        # la marcatura del ramo e' stata riletta dal disco: anche con la regola spenta il nodo resta sul suo ramo finche' non si riconsidera
        # (le intestazioni oltre il blocco marcato vengono rifiutate: synced_headers non arriva a 48, quindi si guarda getchaintips)
        assert any(t["status"] == "invalid" and t["hash"] == tip_n1 for t in n0.getchaintips())
        assert_equal(n0.getblockcount(), 40)
        assert_equal(n0.getbestblockhash(), tip_n0)
        primo_del_ramo = n1.getblockhash(29)
        n0.reconsiderblock(primo_del_ramo)
        self.sync_blocks()
        assert_equal(n0.getblockcount(), 48)
        assert_equal(n0.getbestblockhash(), tip_n1)

        self.log.info("5. confine: biforcazione esattamente 10 sotto la punta -> il riordino avviene")
        self.restart_node(0, extra_args=["-maxreorgdepthheight=1", "-finalizationdelay=0"])
        self.connect_nodes(0, 1)
        self.sync_blocks()
        self.disconnect_nodes(0, 1)
        self.generate(n0, 10, sync_fun=self.no_op)   # n0: 58, finalizzato 48
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_height"], 48)
        self.generate(n1, 11, sync_fun=self.no_op)   # n1: 59, biforcazione a 48 = 10 sotto la punta di n0 = il finalizzato stesso
        self.connect_nodes(0, 1)
        self.sync_blocks()
        assert_equal(n0.getblockcount(), 59)
        assert_equal(n0.getbestblockhash(), n1.getbestblockhash())
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_height"], 49)

        self.log.info("6. confine: biforcazione 11 sotto -> rifiutato; il nodo continua a minare e headers torna uguale a blocks")
        self.disconnect_nodes(0, 1)
        self.generate(n0, 11, sync_fun=self.no_op)   # n0: 70, finalizzato 60
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_height"], 60)
        self.generate(n1, 12, sync_fun=self.no_op)   # n1: 71, biforcazione a 59 = 11 sotto la punta di n0, sotto il finalizzato 60
        tip_n0 = n0.getbestblockhash()
        tip_n1 = n1.getbestblockhash()
        with n0.assert_debug_log(expected_msgs=["DEEP REORG REFUSED"], timeout=60):
            self.connect_nodes(0, 1)
            self.wait_until(lambda: any(t["status"] == "invalid" and t["hash"] == tip_n1 for t in n0.getchaintips()), timeout=60)
        assert_equal(n0.getblockcount(), 70)
        assert_equal(n0.getbestblockhash(), tip_n0)
        assert_equal(n0.getblockchaininfo()["headers"], 70)   # SUBITO dopo il rifiuto: InvalidChainFound ha riportato la miglior intestazione sulla punta
        self.generate(n0, 5, sync_fun=self.no_op)    # n0 continua sul suo ramo: 75 (piu' lavoro di n1, che pero' ha finalizzato 61)
        info = n0.getblockchaininfo()
        assert_equal(info["blocks"], 75)
        assert_equal(info["headers"], 75)             # InvalidChainFound ha riportato la miglior intestazione sulla punta
        # n1 (finalizzato 61) rifiuta il ramo di n0 al primo blocco che scarica (71-75, dipende dai tempi) e lo marca non valido: lo
        # rifiuta per una regola NOSTRA (BLOCK_RIFIUTATO_BB), quindi non punisce chi lo manda. Le due meta' restano collegate: se n1 e' sul ramo
        # sbagliato, chi lo gestisce puo' passare all'altro (punto 7) senza che il nodo sia rimasto solo.
        self.wait_until(lambda: any(t["status"] == "invalid" and t["height"] >= 71 for t in n1.getchaintips()), timeout=60)
        assert_equal(n1.getblockcount(), 71)           # n1 resta sul suo ramo anche se quello di n0 ha piu' lavoro (spaccatura voluta)
        # la punizione scatterebbe con un'intestazione arrivata DOPO il rifiuto: n0 mina un altro blocco (76), n1 lo riceve, lo rifiuta e resta collegato
        peer_prima = [p["id"] for p in n1.getpeerinfo()]
        assert_equal(len(peer_prima), 1)
        with n1.assert_debug_log(expected_msgs=["invalid header received"], unexpected_msgs=["Misbehaving"], timeout=60):
            self.generate(n0, 1, sync_fun=self.no_op)
        n1.syncwithvalidationinterfacequeue()
        n1.ping()
        self.wait_until(lambda: all("pingwait" not in p for p in n1.getpeerinfo()), timeout=60)   # il giro di messaggi dopo il rifiuto e' finito
        assert_equal([p["id"] for p in n1.getpeerinfo()], peer_prima)   # lo STESSO collegamento, non uno rifatto
        assert_equal(n1.getbestblockhash(), tip_n1)

        self.log.info("7. passaggio di proposito all'altro ramo con la regola attiva: invalidateblock + reconsiderblock")
        n0.invalidateblock(n0.getblockhash(60))        # il primo blocco del PROPRIO ramo: la punta scende a 59 e il finalizzato arretra
        assert_equal(n0.getblockcount(), 59)
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_height"], 59)
        n0.reconsiderblock(n1.getblockhash(60))        # il primo blocco dell'ALTRO ramo
        self.wait_until(lambda: n0.getbestblockhash() == tip_n1, timeout=60)
        assert_equal(n0.getblockcount(), 71)
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_height"], 61)

        self.log.info("8. regola non ancora attiva (-maxreorgdepthheight=1000): nessun finalizzato, riordino profondo permesso")
        self.restart_node(0, extra_args=["-maxreorgdepthheight=1000", "-finalizationdelay=0"])
        self.connect_nodes(0, 1)
        self.sync_blocks()
        info = n0.getblockchaininfo()
        assert_equal(info["max_reorg_depth_active"], False)
        assert_equal(info["max_reorg_depth"], 0)
        assert_equal(info["max_reorg_finalized_height"], -1)   # il salvato (61) e' sotto l'altezza di attivazione: non si ripristina
        self.disconnect_nodes(0, 1)
        self.generate(n0, 12, sync_fun=self.no_op)   # n0: 83
        self.generate(n1, 14, sync_fun=self.no_op)   # n1: 85, biforcazione a 71 = 12 sotto la punta di n0
        self.connect_nodes(0, 1)
        self.sync_blocks()
        assert_equal(n0.getblockcount(), 85)
        assert_equal(n0.getbestblockhash(), n1.getbestblockhash())


if __name__ == '__main__':
    MaxReorgDepthTest().main()
