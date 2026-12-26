#!/usr/bin/env python3
# Copyright (c) 2026 BitcoBoost developers
# Distributed under the MIT software license, see the accompanying
# file COPYING or http://www.opensource.org/licenses/mit-license.php.
"""[1.3.0] Limite ai riordini dopo uno SPEGNIMENTO BRUSCO (crash, kill -9).

Prova che puo' fallire: n0 (regola accesa, ritardo 0) rifiuta un ramo di n1 che si biforca sotto il suo finalizzato; SUBITO dopo n0 viene
ucciso con SIGKILL, senza spegnimento pulito (nessuna scrittura finale dello stato). Al riavvio, collegato di nuovo a n1 (ramo con piu'
lavoro), n0 DEVE restare sulla sua catena: marcatura del ramo e finalizzato devono essere gia' su disco (scrittura forzata dopo il rifiuto).
Senza quella scrittura Core avrebbe salvato lo stato solo all'ultima scrittura periodica (o mai, in un nodo appena acceso) e n0 al riavvio
adotterebbe il ramo di n1.
"""
from test_framework.test_framework import BitcoinTestFramework
from test_framework.util import assert_equal

ARGS = ["-maxreorgdepthheight=1", "-finalizationdelay=0"]


class MaxReorgCrashTest(BitcoinTestFramework):
    def set_test_params(self):
        self.num_nodes = 2
        self.setup_clean_chain = True
        self.extra_args = [ARGS, ARGS]

    def uccidi(self, i):
        """SIGKILL: niente spegnimento pulito, niente scrittura finale dello stato su disco."""
        n = self.nodes[i]
        n.process.kill()
        self.wait_until(lambda: n.is_node_stopped(expected_ret_code=-9), timeout=60)

    def run_test(self):
        n0, n1 = self.nodes
        self.generate(n0, 20)                           # comuni 1-20
        self.disconnect_nodes(0, 1)
        self.generate(n0, 12, sync_fun=self.no_op)      # n0: 32, finalizzato 22
        self.generate(n1, 20, sync_fun=self.no_op)      # n1: 40, piu' lavoro, biforcazione a 20 (sotto il finalizzato 22 di n0)
        tip_n0, tip_n1 = n0.getbestblockhash(), n1.getbestblockhash()
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_height"], 22)

        self.log.info("rifiuto del ramo di n1, poi kill -9 di n0 senza spegnimento pulito")
        with n0.assert_debug_log(expected_msgs=["DEEP REORG REFUSED"], timeout=60):
            self.connect_nodes(0, 1)
            self.wait_until(lambda: any(t["status"] == "invalid" and t["hash"] == tip_n1 for t in n0.getchaintips()), timeout=60)
        # scritto su disco nel punto stesso del rifiuto; la RPC puo' arrivare un attimo prima: si aspetta, non si indovina
        self.wait_until(lambda: n0.getblockchaininfo()["max_reorg_finalized_saved_height"] == 22, timeout=30)
        self.uccidi(0)

        self.log.info("riavvio: n0 deve restare sulla sua catena, col ramo di n1 ancora invalido e il finalizzato ripristinato")
        self.start_node(0, extra_args=ARGS)
        assert_equal(n0.getblockcount(), 32)
        assert_equal(n0.getbestblockhash(), tip_n0)
        assert_equal(n0.getblockchaininfo()["max_reorg_finalized_height"], 22)
        self.connect_nodes(0, 1)
        self.wait_until(lambda: any(t["status"] == "invalid" and t["hash"] == tip_n1 for t in n0.getchaintips()), timeout=60)
        assert_equal(n0.getblockcount(), 32)
        assert_equal(n0.getbestblockhash(), tip_n0)


if __name__ == '__main__':
    MaxReorgCrashTest().main()
