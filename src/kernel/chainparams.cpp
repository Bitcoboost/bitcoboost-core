// Copyright (c) 2010 Satoshi Nakamoto
// Copyright (c) 2009-2021 The Bitcoin Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <kernel/chainparams.h>

#include <chainparamsseeds.h>
#include <consensus/amount.h>
#include <consensus/merkle.h>
#include <consensus/params.h>
#include <hash.h>
#include <arith_uint256.h>
#include <kernel/messagestartchars.h>
#include <logging.h>
#include <primitives/block.h>
#include <primitives/transaction.h>
#include <script/interpreter.h>
#include <script/script.h>
#include <uint256.h>
#include <util/chaintype.h>
#include <util/strencodings.h>

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <memory>

static CBlock CreateGenesisBlock(const char* pszTimestamp, const CScript& genesisOutputScript, uint32_t nTime, uint32_t nNonce, uint32_t nBits, int32_t nVersion, const CAmount& genesisReward)
{
    CMutableTransaction txNew;
    txNew.nVersion = 1;
    txNew.vin.resize(1);
    txNew.vout.resize(1);
    txNew.vin[0].scriptSig = CScript() << 486604799 << CScriptNum(4) << std::vector<unsigned char>((const unsigned char*)pszTimestamp, (const unsigned char*)pszTimestamp + strlen(pszTimestamp));
    txNew.vout[0].nValue = genesisReward;
    txNew.vout[0].scriptPubKey = genesisOutputScript;

    CBlock genesis;
    genesis.nTime    = nTime;
    genesis.nBits    = nBits;
    genesis.nNonce   = nNonce;
    genesis.nVersion = nVersion;
    genesis.vtx.push_back(MakeTransactionRef(std::move(txNew)));
    genesis.hashPrevBlock.SetNull();
    genesis.hashMerkleRoot = BlockMerkleRoot(genesis);
    return genesis;
}

/**
 * Build the genesis block. Note that the output of its generation
 * transaction cannot be spent since it did not originally exist in the
 * database.
 *
 * CBlock(hash=000000000019d6, ver=1, hashPrevBlock=00000000000000, hashMerkleRoot=4a5e1e, nTime=1231006505, nBits=1d00ffff, nNonce=2083236893, vtx=1)
 *   CTransaction(hash=4a5e1e, ver=1, vin.size=1, vout.size=1, nLockTime=0)
 *     CTxIn(COutPoint(000000, -1), coinbase 04ffff001d0104455468652054696d65732030332f4a616e2f32303039204368616e63656c6c6f72206f6e206272696e6b206f66207365636f6e64206261696c6f757420666f722062616e6b73)
 *     CTxOut(nValue=50.00000000, scriptPubKey=0x5F1DF16B2B704C8A578D0B)
 *   vMerkleTree: 4a5e1e
 */
static CBlock CreateGenesisBlock(uint32_t nTime, uint32_t nNonce, uint32_t nBits, int32_t nVersion, const CAmount& genesisReward)
{
    const char* pszTimestamp = "The Times 03/Jan/2009 Chancellor on brink of second bailout for banks";
    const CScript genesisOutputScript = CScript() << ParseHex("04678afdb0fe5548271967f1a67130b7105cd6a828e03909a67962e0ea1f61deb649f6bc3f4cef38c4f35504e51ec112de5c384df7ba0b8d578a4c702b6bf11d5f") << OP_CHECKSIG;
    return CreateGenesisBlock(pszTimestamp, genesisOutputScript, nTime, nNonce, nBits, nVersion, genesisReward);
}

/**
 * Main network on which people trade goods and services.
 */
class CMainParams : public CChainParams {
public:
    CMainParams() {
        m_chain_type = ChainType::MAIN;
        consensus.signet_blocks = false;
        consensus.signet_challenge.clear();
        consensus.nSubsidyHalvingInterval = 210000;
        consensus.script_flag_exceptions.clear();
        // BIP heights: per una chain fresca, attiviamo tutti i fork da subito (height 0/1)
        consensus.BIP34Height = 17;
        consensus.BIP34Hash = uint256();
        consensus.BIP65Height = 1;
        consensus.BIP66Height = 1;
        consensus.CSVHeight = 1;
        consensus.SegwitHeight = 0;
        consensus.MinBIP9WarningHeight = 0;

        // Bitcoboost mainnet: powLimit Bitcoin-style (NON testnet).
        // Garantisce difficolta minima sufficiente a difendere la chain dal 51% attack.
        consensus.powLimit = uint256S("0000ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.nPowTargetTimespan = 14 * 24 * 60 * 60; // due settimane
        consensus.nPowTargetSpacing = 10 * 60;            // 10 minuti
        consensus.fPowAllowMinDifficultyBlocks = false;
        consensus.fPowNoRetargeting = false;
        consensus.nRuleChangeActivationThreshold = 1815;  // 90% di 2016
        consensus.nMinerConfirmationWindow = 2016;

        // Bitcoboost: retarget veloce nei primi blocchi del lancio.
        // Per i primi 2016 blocchi retargetiamo ogni 144 blocchi (~1 giorno)
        // invece dei 2016 standard (~2 settimane). Stabilizza la difficolta in early launch.
        consensus.nFastRetargetPeriod = 144;
        consensus.nFastRetargetUntilHeight = 2016;
        consensus.nLwmaTime = 1789120800;   // LWMA: attivazione a DATA (median-time-past)
        consensus.nLwmaHeight = 20100;  // da qui headerssync non pretende nBits costanti
        consensus.nLwmaWindow = 90;
        consensus.nEmergenzaHeight = 28800;   // 1.2.0 discesa d'emergenza: altezza di attivazione (0 = spenta)
        consensus.nEmergenzaAttesa = 7200;
        consensus.nEmergenzaLivelloMax = 5;
        consensus.nEmergenzaCorrettaHeight = 0;   // [1.3.0] 0 = SPENTA sulla rete principale finche' non si decide l'altezza
        consensus.nMaxReorgDepth = 10;        // [1.3.0] limite ai riordini, 10 blocchi
        consensus.nMaxReorgDepthHeight = 0;   // 0 = SPENTA sulla rete principale finche' non si decide l'altezza di attivazione
        consensus.nFinalizationDelay = 7200;  // 2 ore, come Bitcoin ABC (>> tempo di propagazione e validazione di un blocco)

        // BIP9 deployments
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].bit = 28;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].nStartTime = Consensus::BIP9Deployment::NEVER_ACTIVE;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].nTimeout = Consensus::BIP9Deployment::NO_TIMEOUT;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].min_activation_height = 0;

        // Taproot: sempre attivo
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].bit = 2;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].nStartTime = Consensus::BIP9Deployment::ALWAYS_ACTIVE;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].nTimeout = Consensus::BIP9Deployment::NO_TIMEOUT;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].min_activation_height = 0;

        // [1.3.0] lavoro della catena al blocco 33.760 (ultimo punto di controllo), letto dal nodo vivo il 20/12/2026: un nodo nuovo
        // non considera «sincronizzata» una catena con meno lavoro di questo (prima era 0: qualunque catena andava bene)
        consensus.nMinimumChainWork = uint256S("0x00000000000000000000000000000000000000000000000000232f3b6648eb85");
        consensus.defaultAssumeValid = uint256();

        // Bitcoboost: magic bytes nuovi per la mainnet di lancio.
        // Diversi dalla chain di sviluppo (0xFB 0xC0 0xB0 0x57) per garantire che
        // i nodi della chain vecchia NON si confondano con quelli della nuova.
        pchMessageStart[0] = 0xBB;
        pchMessageStart[1] = 0x16;
        pchMessageStart[2] = 0x06;
        pchMessageStart[3] = 0x26;
        nDefaultPort = 38210;
        nPruneAfterHeight = 100000;
        m_assumed_blockchain_size = 1;
        m_assumed_chain_state_size = 1;

        // ============================================================
        // BITCOBOOST GENESIS BLOCK
        // ============================================================
        // I valori qui sotto sono PLACEHOLDER. Vanno computati al momento della
        // compilazione di lancio con un tool dedicato (gen_genesis.py o equivalente)
        // che faccia loop sul nNonce fino a trovare un hash valido sotto powLimit.
        //
        // Procedura prima del lancio:
        //   1. Aggiornare LAUNCH_TIMESTAMP al momento del lancio reale
        //   2. Eseguire il genesis miner per trovare nNonce valido
        //   3. Aggiornare GENESIS_HASH e GENESIS_MERKLE con i valori computati
        //   4. RIATTIVARE gli assert qui sotto
        // ============================================================
        {
            const char* pszTimestamp = "Bitcoboost fair-launch 2026-05-09 - opportunity for everyone";
            const CScript genesisOutputScript =
                CScript() << ParseHex("04678afdb0fe5548271967f1a67130b7105cd6a828e03909a67962e0ea1f61deb649f6bc3f4cef38c4f35504e51ec112de5c384df7ba0b8d578a4c702b6bf11d5f")
                          << OP_CHECKSIG;

            // PLACEHOLDER values - DA SOSTITUIRE prima del lancio
            const uint32_t nTime  = 1778351316;  // 2026-05-09 18:28:36 UTC
            const uint32_t nNonce = 19717;       // 2026-05-09 mining genesis (X16RV2, target 1f00ffff)
            const uint32_t nBits  = 0x1f00ffff;  // genesis-only easy difficulty (Litecoin-style); chain runs at powLimit 00000000ffff... after

            genesis = CreateGenesisBlock(pszTimestamp, genesisOutputScript, nTime, nNonce, nBits, 1, 50 * COIN);
            consensus.hashGenesisBlock = genesis.GetHash();
            // [BB-LAUNCH] GENESIS MINER - attivato con -DBB_GENESIS_MINER
#ifdef BB_GENESIS_MINER
            if (genesis.nNonce == 0) {
                fprintf(stderr, "\n=== BB-LAUNCH GENESIS MINER ===\n");
                fprintf(stderr, "powLimit (consensus): %s\n", consensus.powLimit.GetHex().c_str());
                arith_uint256 target;
                target.SetCompact(genesis.nBits);
                fprintf(stderr, "target (from nBits %08x): %s\n", genesis.nBits, target.GetHex().c_str());
                fprintf(stderr, "Mining...\n");
                uint32_t nonce = 0;
                uint256 hash;
                time_t start = time(NULL);
                while (true) {
                    genesis.nNonce = nonce;
                    hash = genesis.GetHash();
                    if (UintToArith256(hash) <= target) {
                        time_t elapsed = time(NULL) - start;
                        fprintf(stderr, "\n=== GENESIS FOUND in %ld seconds ===\n", (long)elapsed);
                        fprintf(stderr, "nNonce         = %u\n", nonce);
                        fprintf(stderr, "hashGenesis    = 0x%s\n", hash.ToString().c_str());
                        fprintf(stderr, "hashMerkleRoot = 0x%s\n", genesis.hashMerkleRoot.ToString().c_str());
                        fprintf(stderr, "nTime          = %u\n", genesis.nTime);
                        fprintf(stderr, "==============================\n");
                        std::abort();
                    }
                    nonce++;
                    if ((nonce & 0xFFFFF) == 0) {
                        time_t now = time(NULL);
                        long el = (long)(now - start);
                        double rate = el > 0 ? (double)nonce / (double)el : 0.0;
                        fprintf(stderr, "[mining] nonce=%u, rate=%.0f H/s, elapsed=%lds\n", nonce, rate, el);
                    }
                    if (nonce == 0) {
                        fprintf(stderr, "WARNING: nonce overflow, mining failed!\n");
                        std::abort();
                    }
                }
            }
#endif


            // ============================================================
            // SECURITY ASSERTS - DA RIATTIVARE prima del lancio
            // ============================================================
            // Quando il genesis e stato computato, sostituire i due commenti
            // qui sotto con assert reali tipo:
            //   assert(consensus.hashGenesisBlock == uint256S("0x...computed_hash..."));
            //   assert(genesis.hashMerkleRoot == uint256S("0x...computed_merkle..."));
            //
            // [BB-LAUNCH] SECURITY ASSERTS REENABLED (post-genesis-mining 2026-05-09)
            assert(consensus.hashGenesisBlock == uint256S("0x00008e92cdd72d798964ea9833c612371e93ddbcbb6a8a1ffe71e591f5b017df"));
            assert(genesis.hashMerkleRoot == uint256S("0xec73889053e9e804e45018ca6640a9b00e7378da75b5cc351d25992b762f1105"));
        }

        // DNS seed nodes Bitcoboost.
        // VANNO REGISTRATI prima del lancio con record A puntati a 2-3 VPS attive
        // che eseguono bitcoboostd come full node always-on.
        vSeeds.clear();
        vSeeds.emplace_back("seed1.bitcoboost.com");
        vSeeds.emplace_back("seed2.bitcoboost.com");
        vSeeds.emplace_back("seed3.bitcoboost.com");
        // [1.3.0] the same three nodes, used when DNS does not answer (BIP155: network, length, address, port)
        vFixedSeeds = std::vector<uint8_t>{
            0x01, 0x04, 0x33, 0x4b, 0x46, 0x74, 0x95, 0x42,   // seed1.bitcoboost.com
            0x01, 0x04, 0x39, 0x80, 0xc2, 0x1a, 0x95, 0x42,   // seed2.bitcoboost.com
            0x01, 0x04, 0xbb, 0x7c, 0xa6, 0xcc, 0x95, 0x42,   // seed3.bitcoboost.com
        };

        // Address prefixes (mantenuti dalla chain precedente per coerenza identita)
        base58Prefixes[PUBKEY_ADDRESS] = std::vector<unsigned char>(1, 25);   // 'B'
        base58Prefixes[SCRIPT_ADDRESS] = std::vector<unsigned char>(1, 85);
        base58Prefixes[SECRET_KEY]     = std::vector<unsigned char>(1, 153);
        base58Prefixes[EXT_PUBLIC_KEY] = {0x04, 0xBB, 0x61, 0xB0};
        base58Prefixes[EXT_SECRET_KEY] = {0x04, 0xBB, 0x5A, 0xC0};

        bech32_hrp = "bb";

        fDefaultConsistencyChecks = false;
        m_is_mockable_chain = false;

        // Checkpoint vuoti: chain fresca, niente da hard-codare ancora.
        // Si potranno aggiungere checkpoint dopo il lancio man mano che
        // i blocchi consolidati superano migliaia di confirmations.
        // Checkpoint placeholder: solo il genesis (altezza 0).
        // E necessario almeno un checkpoint nella mappa, perche
        // CCheckpointData::GetHeight() fa rbegin()->first che su una
        // mappa vuota e undefined behavior (segfault).
        // Si aggiungeranno checkpoint reali in release future man mano
        // che i blocchi consolidati superano migliaia di confirmations.
        checkpointData = {
            {
                {0, consensus.hashGenesisBlock},
                {840, uint256S("0000002d1874ec0c1374808e01192f62103adfea7ad474526b01c4f7b88cdbf0")},
                {1500, uint256S("0000000041930cc785c8ad4caf8afc026fdc5d179a41f89db294136c38e2cd42")},
                {1640, uint256S("000000003581dd9c41a96d9e500a5a7094cbf0a14bd7923a942edc882eae8fa9")},
                {1880, uint256S("00000000897ebe8e92b482eedf08b40746d40cb896029bda6d5e93c91420c8a0")},
                {2100, uint256S("00000001fed99603b6d750864ff043fd32d67519cee0d80aba676da275521be9")},
                {2660, uint256S("000000009c5a62410be564294a02fb0400ddb0c31bbfe6e103c0965ca3edbc80")},
                {3240, uint256S("000000005f298a3af1a06e3494723ca0043cd5a4f180498cbf103c847f71f852")},
                {3740, uint256S("0000000122b0dd1df2354e0d6ff5820ac1ff826aec2f03275571aaf310685a67")},
                {4040, uint256S("0000000077050b48386d229b3f2172fd4742d6bc98aaa62bd09387577d9dc3fb")},
                {4180, uint256S("0000000009bee0c94ca69ec3acc2b9b70da1ff1b66fb82f0395c3b29598816e6")},
                {4340, uint256S("00000000918646f8dc53022d6f2d0b45cf170ce3bf0b1ca71b9dda14e868b8b3")},
                {4580, uint256S("000000001c42b1750393b63bfc397dcd570245e40a481a6b0c43e9b2a05858dd")},
                {4740, uint256S("000000000dd0a2501141f61e61c89216c849b2790218de06a0905241aa7c395d")},
                {4960, uint256S("000000002aab82b30e62f735b98f61611fb14f02125a55757f491bdac0d5f928")},
                {7540, uint256S("000000004cbcff6c7c1f9330b704b9598c9ede9b3501dff5ac011a13edd6bac0")},
                {8120, uint256S("0000000001d832ca31a03906f340f18a83aa08e99d3001939788a55619efd181")},
                {8260, uint256S("00000000094b5f247c407fa5005ec985bb424e7ab654355f2e219cc4fbebf66a")},
                {8440, uint256S("0000000012214aae2069c36ac3c8355cf4afa95ff8e9f9cda0033d266b86a531")},
                {9340, uint256S("000000001570a17860b7a662c9f2fefe0fd4e593d0b7d0c562927e97658ee0b3")},
                {10100, uint256S("00000000068173ae8bf7588f662efa398041baaa1cec7f8d8a27003797a8697e")},
                {10280, uint256S("000000000666126bd288356eb5a06ba418422307f8ab941ace5177b85fcb80ba")},
                {10380, uint256S("0000000000d84798de81c2a9c7fccde753c70c49d1caaf1b37342623c1a1c878")},
                {10600, uint256S("0000000004288aaf035cc7f0625b2074a7a1d84b04f6cced3d27a70763c893a1")},
                {10800, uint256S("000000000237341d3d3f0172d991a79e6e552e4b53169bfc2142d61273eb9413")},
                {10940, uint256S("00000000040cf12dd4982cc15c0e6516a84ddb6e3b99d7261ec45a501ff38764")},
                {11080, uint256S("0000000003aebbdf2fffe872177d766e8549f46686ca8ae5e866aef615431c2a")},
                {11220, uint256S("000000000558147bbc0a0470d19bd1592cf809af992ec2d2a05a07f1df328889")},
                {11320, uint256S("000000000693770481d9d1c0769c45ccfa61b8d684ffb8c5b8603f566ded8615")},
                {11420, uint256S("0000000000b67a0516a2e675b151809b4fb227aa180c5d79591cd6de0ca5e33f")},
                {11600, uint256S("0000000000952e73d7069c4fb5219747c6a0d07e526f1bbd9cd5cca199c981fa")},
                {11760, uint256S("0000000002cf7ed61b5a69dda712b8112c3d740a8a10bff811d9aef19a1c9422")},
                {11880, uint256S("00000000046fd4d0254808b872e6c553fed52044e9aec469b9c32211be74429d")},
                {11980, uint256S("0000000004d01bc8012a2b6b1f0b960c6e3d406b0ed0dbe564d44f52461fd70d")},
                {12240, uint256S("000000000990083f2ec71b047775dd1431989acd105188494b022c9deaec943d")},
                {12520, uint256S("000000000282e4248efc9bd87827125b383de8c2836e6b07ce2fa29c54ff07f5")},
                {12720, uint256S("000000000868b606f5cc7533446185202b473bb9d8546d6720edda41686a86ce")},
                {12960, uint256S("000000000545150dcfa6f4c9100d2f79c909d5aafefaecfe687d8051174eba25")},
                {13200, uint256S("00000000009ea1baa4c59ad2223f1856b724725866f594214074fcf996516d40")},
                {13500, uint256S("00000000059bdf93b4e7bf588fe0dbea7174c0076d26ad728d92c903e9f3f762")},
                {13660, uint256S("0000000002a11746756bfe7d4977601c8ded7a97f70336ac6995918533043b62")},
                {13980, uint256S("00000000026d405792886e008b616e36edf9bc985cbe80dd14cf27d422202821")},
                {14120, uint256S("00000000058b4201ce26efdb50047f8834c077d4c2592ece4d597b400952e56e")},
                {14260, uint256S("0000000005171fe862bc31c3058b72fdbcc08806c16eeac98565b2c37e400daf")},
                {14360, uint256S("0000000000d55375fc0c7fb2094bcd69089f6e3329e40eee2f6ad7e13126deda")},
                {14460, uint256S("000000000531ee15242cd94ba402a150bc450f8c2fe57f45f9361cd771e0b7ea")},
                {14560, uint256S("000000000023f6303f8d2294b53ad44bdad60d4447a7ae2b7c3cc62b733f0315")},
                {14740, uint256S("00000000053a2c71c0a2f413a8460d7b97c19ea2f9e45f5728dd592f0a63a0be")},
                {15520, uint256S("0000000003cd3b08b82a9a381d41d3c057e22b2989cd551ae7a53064a96ec9c7")},
                {17280, uint256S("0000000001998ab7cc1eec14ad2dc222d3234bc5819a22f40d7b7c716318a15d")},
                {18280, uint256S("00000000007d550b47bc8b14df870240a4cc0d29a57aa35f74385ced78fdfcb0")},
                {18460, uint256S("00000000008c3d8245e1cd43a5fda4eb67f9b3121b78eb336cebcadff0f5d162")},
                {18560, uint256S("00000000014762a2f89f3062e1dc15d400e66f364f37e056d492bfccfe8fb2a6")},
                {18960, uint256S("0000000000c86f936030d8284fcf066d1c1068add738e0c70bb60a166c08f902")},
                {19180, uint256S("00000000014e645f336cf8f2e6dc5e3dacea2064196ea17f1b0ae71814eac878")},
                {19380, uint256S("000000000061401e2116b4eee2021858196c549163d2b1db9339094962d6ef45")},
                {19620, uint256S("0000000000cea9b3b37d16f1c71fec3e081f41549641961a60bee35682b14850")},
                {19860, uint256S("0000000000fd7799fc643aacefd108b4b53d60f44e5f22291b79043afde929fc")},
                {19960, uint256S("0000000000a0eca47f5be902dd4218a52a329d87d3e396bcffcc3904f92292ed")},
                {20060, uint256S("000000000174ffc0c83d51710ee61b03183165619bb5bbbc328a7c0856118a38")},
                {20220, uint256S("0000000003925cad40add90e70f7af91072f04012d2be9a59529033cc9578015")},
                {20340, uint256S("0000000003aa4a8858ae1af79cb74f076195b9f1c2f8a739c0d1356e8ea24d8c")},
                {20480, uint256S("000000000048cb72327253a6249985da3f691bfc8c0292958e9ed474da43b2f8")},
                {20620, uint256S("0000000002ab00ae75cd0dfac726f3f2c0b936b23ac6f95c45f22e818b2a3002")},
                {20780, uint256S("0000000003ac679d85f7b3125a35ff1fbafb07a3fac172f624735b5befd3290c")},
                {20900, uint256S("00000000041558aea4dd562b25990c8da8dbd389b736f53b5b0a860834cbb57e")},
                {21020, uint256S("0000000001995acdced2ec739df693c63ba815aae797d2761bda2bad94882be8")},
                {21140, uint256S("0000000001db8514925c1e049a97ac1c7090713db06d51f1cf534b32cb8a4232")},
                {21280, uint256S("0000000009778fdac9f68f65e1a26129aa295e9172a1503407bf5c97def7aeb3")},
                {21420, uint256S("0000000009676f511364574e54f83c3891d6d07f9c3f917f01a3feca27d0ba46")},
                {21580, uint256S("0000000005bf22c1592de8c186eccb65869eda4d6a0928628023d3d6f1f94ff8")},
                {21700, uint256S("0000000000b1467469d136adfef9d50fd286776deedd131462ff5f7d1cfa8f61")},
                {21880, uint256S("0000000005de5a4e99ac3a061c26e627222a6a245f59ed1aacdf3c64b94910ca")},
                {22020, uint256S("000000000128fe678d5ede5197192f847810c3fc32e892f7d5a33c7bf71e8d71")},
                {22140, uint256S("000000000236567dc1889358459b206de14721ed82dd5063d1507f37cc45bdc1")},
                {22280, uint256S("0000000002c14d262ee8673dbfa04680b4a0b585f10ded0629e53d1129528e61")},
                {22420, uint256S("000000000539400ea0740d4da0b86fca231e06404531e0152a07c2463022c74c")},
                {22600, uint256S("000000000208f4cbbc791da045aef8574248f715f5bdd2c627ee390bfaf8da70")},
                {22740, uint256S("000000000193ccb4ab2317fdccd091caea78c93f0cf4210485b754d6119932eb")},
                {22860, uint256S("000000000394c46c5ae14cbc227fe6fa770fcad6f3a5c6b1d8a846ad0ffdaaa2")},
                {23420, uint256S("0000000002bd73c748dff8d1f499d6d704e5671c8c0befdc335b4852fe5b64dd")},
                {23580, uint256S("00000000035182c8c67716707e50eb5d27bc8463861fa33a5226b670ccc8d4b9")},
                {23720, uint256S("0000000003385f599d3ce5b1f17cb43a85660cf1f4c20a1f8d769ba373b8761d")},
                {23860, uint256S("000000000374f57207e646ef20bb0e685c37fb0dbb7015df6ea1cb3c4c654b23")},
                {24000, uint256S("0000000004d15e08349d5439de825bbb8692ee0989bf6d9af18c915dadfc82ee")},
                {24160, uint256S("0000000006fe548f54aca68ab56cb0d55f4c9d604bccf7c866ff429d440a168e")},
                {24280, uint256S("00000000039668c4345a1222fd815fd3094b619efe6875d988da31026e916458")},
                {24420, uint256S("0000000001d907708f612708917708955392228e95a04cbec608b9ba028e3520")},
                {24560, uint256S("0000000003fc43bbdc115de0e4bc3c50d41e9e384500cca92b4ae545557a649e")},
                {24720, uint256S("0000000002100656ecda6809881d9a12559aacf818d0fab86f6335b27e7c8de6")},
                {24860, uint256S("0000000000facd809f5e54e0be6f5207b9ba47a3d62639f0012ac1376b6762af")},
                {25020, uint256S("0000000002046d5cc82b777f2d9ebd16412360c6a120b722711ab7176d0d06f1")},
                {25160, uint256S("0000000000db4b850559dfc9cccf2e8f1bec0b6e600e0da2bc4ac0be289fc8ae")},
                {25300, uint256S("00000000001398790267d4d1af1e5c8efc40ca06f24add947fef222dba85ec85")},
                {25440, uint256S("000000000211ccb62ec486799ee6bccf1df7bb6b42ad7d4036c9146fcd3f608f")},
                {25580, uint256S("0000000000ecd849db4bd2ee5fb4aa86a2ea9f18dca755fc3bb7600660dc982b")},
                {25720, uint256S("0000000003e6fad13758430070b0aa7d0007b2013dc768164b88afd1911d2dfb")},
                {25880, uint256S("0000000001dfc6979138a277b7fd529dd58affd93d0639afba715313333950a8")},
                {26020, uint256S("0000000000d32f3b19e745f1f77e08da3764e85161040191d84328040222026a")},
                {26160, uint256S("0000000000638b6366b2eeb990aad1abc198bb1d2798672521ddf47843354e24")},
                {26300, uint256S("000000000210d55f9b6641df2ac2435825cc2c0099091fc49f8f322739589fbf")},
                {26440, uint256S("000000000044c3f0d4205438115abc332718a0c7cd79eafbc32d83812b4d763b")},
                {27560, uint256S("000000000690ad9f77bba63f534b4d4d4b8f0a3692b79ae41e70ba9fa2384159")},
                {28600, uint256S("0000000000d1f03f64f45ad4e449f862d291fe17d367f8f67b841d35c1cec790")},
                {29620, uint256S("0000000000935d84b2d2f00eed103904a348d9cf493eec161c376c8786a800e5")},
                {30640, uint256S("000000000052b5d81e6b9888de12ac7eda0158f8efeda5710f79e7258f6abedc")},
                {31640, uint256S("0000000000577c23e1230a25738e1a2f7c1ef87d2de378fbf5c60548b51eca8c")},
                {32640, uint256S("00000000006bf575e7e52f0188003091f7b9505fffc9d026ba6fc738308a4c77")},
                {33760, uint256S("0000000000a48860a5da8cf44829d444892bc101fde1ba3259e179772920a864")},
            }
        };

        m_assumeutxo_data = {
            // Vuoto: non abbiamo ancora UTXO assumevalid da fornire
        };

        // chainTxData: statistiche reali Bitcoboost (azzerato per chain fresca).
        // Verra aggiornato in release future con dati reali della chain.
        chainTxData = ChainTxData{
            .nTime    = 0,
            .nTxCount = 0,
            .dTxRate  = 0.0,
        };
    }
};

/**
 * Testnet (v3): public test network which is reset from time to time.
 */
class CTestNetParams : public CChainParams {
public:
    CTestNetParams() {
        m_chain_type = ChainType::TESTNET;
        consensus.signet_blocks = false;
        consensus.signet_challenge.clear();
        consensus.nSubsidyHalvingInterval = 210000;
        consensus.script_flag_exceptions.clear();   // [1.3.0] rete di prova con le regole della rete vera
        consensus.BIP34Height = 17;
        consensus.BIP34Hash = uint256();
        consensus.BIP65Height = 1;
        consensus.BIP66Height = 1;
        consensus.CSVHeight = 1;
        consensus.SegwitHeight = 0;
        consensus.MinBIP9WarningHeight = 0;
        consensus.powLimit = uint256S("7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.nPowTargetTimespan = 14 * 24 * 60 * 60; // two weeks
        consensus.nPowTargetSpacing = 10 * 60;
        consensus.fPowAllowMinDifficultyBlocks = false;
        consensus.fPowNoRetargeting = false;
        consensus.nRuleChangeActivationThreshold = 1512; // 75% for testchains
        consensus.nMinerConfirmationWindow = 2016; // nPowTargetTimespan / nPowTargetSpacing
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].bit = 28;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].nStartTime = Consensus::BIP9Deployment::NEVER_ACTIVE;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].nTimeout = Consensus::BIP9Deployment::NO_TIMEOUT;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].min_activation_height = 0; // No activation delay

        // Deployment of Taproot (BIPs 340-342)
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].bit = 2;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].nStartTime = Consensus::BIP9Deployment::ALWAYS_ACTIVE;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].nTimeout = Consensus::BIP9Deployment::NO_TIMEOUT;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].min_activation_height = 0; // No activation delay

        consensus.nMaxReorgDepth = 10;        // [1.3.0] limite ai riordini anche in testnet
        consensus.nMaxReorgDepthHeight = 300;
        consensus.nLwmaHeight = 1;
        consensus.nLwmaWindow = 90;
        consensus.nEmergenzaHeight = 100;
        consensus.nEmergenzaAttesa = 7200;
        consensus.nEmergenzaLivelloMax = 5;
        consensus.nEmergenzaCorrettaHeight = 300;
        consensus.nFinalizationDelay = 7200;
        consensus.nMinimumChainWork = uint256();
	consensus.defaultAssumeValid = uint256();

        pchMessageStart[0] = 0xBB;   // prima era il codice della rete di prova di Bitcoin
        pchMessageStart[1] = 0x13;
        pchMessageStart[2] = 0x7E;
        pchMessageStart[3] = 0x57;
        nDefaultPort = 38310;   // 38210 e' la rete vera
        nPruneAfterHeight = 1000;
        m_assumed_blockchain_size = 42;
        m_assumed_chain_state_size = 3;

// ===== Bitcoboost TESTNET genesis =====
// ===== Bitcoboost TESTNET genesis =====
genesis = CreateGenesisBlock(1797724800, 0, 0x207fffff, 1, 50 * COIN);   // [1.3.0] catena di prova nuova
consensus.hashGenesisBlock = genesis.GetHash();

        vFixedSeeds.clear();
        vSeeds.clear();
        // nodes with support for servicebits filtering should be at the top
        // BB: disabled seed: emplace_back("testnet-seed.bitcoin.jonasschnelli.ch.");
        // BB: disabled seed: emplace_back("seed.tbtc.petertodd.net.");
        // BB: disabled seed: emplace_back("seed.testnet.bitcoin.sprovoost.nl.");
        // BB: disabled seed: emplace_back("testnet-seed.bluematt.me."); // Just a static list of stable node(s), only supports x9

        base58Prefixes[PUBKEY_ADDRESS] = std::vector<unsigned char>(1,111);
        base58Prefixes[SCRIPT_ADDRESS] = std::vector<unsigned char>(1,196);
        base58Prefixes[SECRET_KEY] =     std::vector<unsigned char>(1,239);
        base58Prefixes[EXT_PUBLIC_KEY] = {0x04, 0x35, 0x87, 0xCF};
        base58Prefixes[EXT_SECRET_KEY] = {0x04, 0x35, 0x83, 0x94};

        bech32_hrp = "tb";

        vFixedSeeds.clear();   // erano nodi di Bitcoin

        fDefaultConsistencyChecks = false;
        m_is_mockable_chain = false;

        checkpointData = {
            {
                {0, consensus.hashGenesisBlock},
            }
        };

        m_assumeutxo_data = {};

        chainTxData = ChainTxData{
            .nTime    = 0,
            .nTxCount = 0,
            .dTxRate  = 0,
        };
    }
};

/**
 * Signet: test network with an additional consensus parameter (see BIP325).
 */
class SigNetParams : public CChainParams {
public:
    explicit SigNetParams(const SigNetOptions& options)
    {
        std::vector<uint8_t> bin;
        vSeeds.clear();
        vSeeds.emplace_back("regtest-seed.bitcoboost.example");

        if (!options.challenge) {
            bin = ParseHex("512103ad5e0edad18cb1f0fc0d28a3d4f1f3e445640337489abb10404f2d1e086be430210359ef5021964fe22d6f8e05b2463c9540ce96883fe3b278760f048f5189f2e6c452ae");
            // BB: disabled seed: emplace_back("seed.signet.bitcoin.sprovoost.nl.");

            // Hardcoded nodes can be removed once there are more DNS seeds
            // BB: disabled seed: emplace_back("178.128.221.177");
            // BB: disabled seed: emplace_back("v7ajjeirttkbnt32wpy3c6w3emwnfr3fkla7hpxcfokr3ysd3kqtzmqd.onion:38333");

            consensus.nMinimumChainWork = uint256();
	    consensus.defaultAssumeValid = uint256();

            m_assumed_blockchain_size = 1;
            m_assumed_chain_state_size = 0;
            chainTxData = ChainTxData{
                // Data from RPC: getchaintxstats 4096 0000000870f15246ba23c16e370a7ffb1fc8a3dcf8cb4492882ed4b0e3d4cd26
                .nTime    = 1706331472,
                .nTxCount = 2425380,
                .dTxRate  = 0.008277759863833788,
            };
        } else {
            bin = *options.challenge;
            consensus.nMinimumChainWork = uint256{};
            consensus.defaultAssumeValid = uint256{};
            m_assumed_blockchain_size = 0;
            m_assumed_chain_state_size = 0;
            chainTxData = ChainTxData{
                0,
                0,
                0,
            };
            LogPrintf("Signet with challenge %s\n", HexStr(bin));
        }

        if (options.seeds) {
            vSeeds = *options.seeds;
        }

        m_chain_type = ChainType::SIGNET;
        consensus.signet_blocks = true;
        consensus.signet_challenge.assign(bin.begin(), bin.end());
        consensus.nSubsidyHalvingInterval = 210000;
        consensus.BIP34Height = 1;
        consensus.BIP34Hash = uint256{};
        consensus.BIP65Height = 1;
        consensus.BIP66Height = 1;
        consensus.CSVHeight = 1;
        consensus.SegwitHeight = 1;
        consensus.nPowTargetTimespan = 14 * 24 * 60 * 60; // two weeks
        consensus.nPowTargetSpacing = 10 * 60;
        consensus.fPowAllowMinDifficultyBlocks = false;
        consensus.fPowNoRetargeting = false;
        consensus.nRuleChangeActivationThreshold = 1815; // 90% of 2016
        consensus.nMinerConfirmationWindow = 2016; // nPowTargetTimespan / nPowTargetSpacing
        consensus.MinBIP9WarningHeight = 0;
        consensus.powLimit = uint256S("7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].bit = 28;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].nStartTime = Consensus::BIP9Deployment::NEVER_ACTIVE;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].nTimeout = Consensus::BIP9Deployment::NO_TIMEOUT;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].min_activation_height = 0; // No activation delay

        // Activation of Taproot (BIPs 340-342)
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].bit = 2;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].nStartTime = Consensus::BIP9Deployment::ALWAYS_ACTIVE;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].nTimeout = Consensus::BIP9Deployment::NO_TIMEOUT;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].min_activation_height = 0; // No activation delay

        // message start is defined as the first 4 bytes of the sha256d of the block script
        HashWriter h{};
        h << consensus.signet_challenge;
        uint256 hash = h.GetHash();
        std::copy_n(hash.begin(), 4, pchMessageStart.begin());

        nDefaultPort = 38220;
        nPruneAfterHeight = 1000;

        // ===== Bitcoboost SIGNET genesis =====
{
    const char* pszTimestamp = "Bitcoboost mainnet genesis - 2025-11-02";
    const CScript genesisOutputScript =
        CScript() << ParseHex("04678afdb0fe5548271967f1a67130b7105cd6a828e03909a67962e0ea1f61deb649f6bc3f4cef38c4f35504e51ec112de5c384df7ba0b8d578a4c702b6bf11d5f")
                  << OP_CHECKSIG;

    const uint32_t nTime  = 1762086000;
    const uint32_t nNonce = 269765;
    const uint32_t nBits  = 0x1f0ffff0;

    genesis = CreateGenesisBlock(pszTimestamp, genesisOutputScript, nTime, nNonce, nBits, 1, 50 * COIN);
consensus.hashGenesisBlock = genesis.GetHash();
        // [BB2 TEMP] assert merkle disabilitata
// // [BB2 TEMP] assert genesis hash disabilitata
}

// ASSERT DISABLED: /* assert(disabled) */
// ASSERT DISABLED: /* assert(disabled) */


        vFixedSeeds.clear();

        m_assumeutxo_data = {
            {
                .height = 160'000,
                .hash_serialized = AssumeutxoHash{uint256S("0xfe0a44309b74d6b5883d246cb419c6221bcccf0b308c9b59b7d70783dbdf928a")},
                .nChainTx = 2289496,
                .blockhash = uint256S("0x0000003ca3c99aff040f2563c2ad8f8ec88bd0fd6b8f0895cfaf1ef90353a62c")
            }
        };

        base58Prefixes[PUBKEY_ADDRESS] = std::vector<unsigned char>(1,111);
        base58Prefixes[SCRIPT_ADDRESS] = std::vector<unsigned char>(1,196);
        base58Prefixes[SECRET_KEY] =     std::vector<unsigned char>(1,239);
        base58Prefixes[EXT_PUBLIC_KEY] = {0x04, 0x35, 0x87, 0xCF};
        base58Prefixes[EXT_SECRET_KEY] = {0x04, 0x35, 0x83, 0x94};

        bech32_hrp = "tb";

        fDefaultConsistencyChecks = false;
        m_is_mockable_chain = false;
    }
};

/**
 * Regression test: intended for private networks only. Has minimal difficulty to ensure that
 * blocks can be found instantly.
 */
class CRegTestParams : public CChainParams
{
public:
    explicit CRegTestParams(const RegTestOptions& opts)
    {
        m_chain_type = ChainType::REGTEST;
        consensus.signet_blocks = false;
        consensus.signet_challenge.clear();
        consensus.nSubsidyHalvingInterval = 150;
        consensus.BIP34Height = 1; // Always active unless overridden
        consensus.BIP34Hash = uint256();
        consensus.BIP65Height = 1;  // Always active unless overridden
        consensus.BIP66Height = 1;  // Always active unless overridden
        consensus.CSVHeight = 1;    // Always active unless overridden
        consensus.SegwitHeight = 0; // Always active unless overridden
        consensus.MinBIP9WarningHeight = 0;
        consensus.powLimit = uint256S("7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
        consensus.nPowTargetTimespan = 14 * 24 * 60 * 60; // two weeks
        consensus.nPowTargetSpacing = 10 * 60;
        consensus.fPowAllowMinDifficultyBlocks = true;
        consensus.fPowNoRetargeting = true;
        consensus.nRuleChangeActivationThreshold = 108; // 75% for testchains
        consensus.nMinerConfirmationWindow = 144; // Faster than normal for regtest (144 instead of 2016)

        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].bit = 28;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].nStartTime = 0;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].nTimeout = Consensus::BIP9Deployment::NO_TIMEOUT;
        consensus.vDeployments[Consensus::DEPLOYMENT_TESTDUMMY].min_activation_height = 0; // No activation delay

        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].bit = 2;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].nStartTime = Consensus::BIP9Deployment::ALWAYS_ACTIVE;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].nTimeout = Consensus::BIP9Deployment::NO_TIMEOUT;
        consensus.vDeployments[Consensus::DEPLOYMENT_TAPROOT].min_activation_height = 0; // No activation delay

        consensus.nMinimumChainWork = uint256{};
        consensus.defaultAssumeValid = uint256{};

        pchMessageStart[0] = 0xfa;
        pchMessageStart[1] = 0xbf;
        pchMessageStart[2] = 0xb5;
        pchMessageStart[3] = 0xda;
        nDefaultPort = 38230;
        nPruneAfterHeight = opts.fastprune ? 100 : 1000;
        m_assumed_blockchain_size = 0;
        m_assumed_chain_state_size = 0;

        if (opts.emergenza_height > 0) {   // [1.3.0] banco: LWMA e discesa d'emergenza come sulla rete vera
            consensus.fPowAllowMinDifficultyBlocks = false;
            consensus.nLwmaHeight = opts.emergenza_height;
            consensus.nEmergenzaHeight = opts.emergenza_height;
            consensus.nEmergenzaCorrettaHeight = opts.emergenza_corretta_height;
        }
        consensus.nMaxReorgDepth = 10;
        consensus.nMaxReorgDepthHeight = opts.max_reorg_depth_height;   // regtest: 0 = spenta (default), -maxreorgdepthheight=1 = attiva da subito
        consensus.nFinalizationDelay = opts.finalization_delay;         // regtest: -finalizationdelay=<s> (default 7200; 0 = subito)

        for (const auto& [dep, height] : opts.activation_heights) {
            switch (dep) {
            case Consensus::BuriedDeployment::DEPLOYMENT_SEGWIT:
                consensus.SegwitHeight = int{height};
                break;
            case Consensus::BuriedDeployment::DEPLOYMENT_HEIGHTINCB:
                consensus.BIP34Height = int{height};
                break;
            case Consensus::BuriedDeployment::DEPLOYMENT_DERSIG:
                consensus.BIP66Height = int{height};
                break;
            case Consensus::BuriedDeployment::DEPLOYMENT_CLTV:
                consensus.BIP65Height = int{height};
                break;
            case Consensus::BuriedDeployment::DEPLOYMENT_CSV:
                consensus.CSVHeight = int{height};
                break;
            }
        }

        for (const auto& [deployment_pos, version_bits_params] : opts.version_bits_parameters) {
            consensus.vDeployments[deployment_pos].nStartTime = version_bits_params.start_time;
            consensus.vDeployments[deployment_pos].nTimeout = version_bits_params.timeout;
            consensus.vDeployments[deployment_pos].min_activation_height = version_bits_params.min_activation_height;
        }

// ===== Bitcoboost REGTEST genesis =====
genesis = CreateGenesisBlock(1296688602, 2, 0x207fffff, 1, 50 * COIN);
consensus.hashGenesisBlock = genesis.GetHash();
        // ASSERT DISABLED: /* assert(disabled) */
// ASSERT DISABLED: /* assert(disabled) */


        vFixedSeeds.clear(); //!< Regtest mode doesn't have any fixed seeds.
        vSeeds.clear(); //!< Regtest mode doesn't have any seeds.


        fDefaultConsistencyChecks = true;
        m_is_mockable_chain = true;

        checkpointData = {
    {
        {0, uint256S("0f9188f13cb7b2c71f2a335e3a4fc328bf5beb436012afca590b1a11466e2206")},
    }
};

        m_assumeutxo_data = {
            {
                .height = 110,
                .hash_serialized = AssumeutxoHash{uint256S("0x6657b736d4fe4db0cbc796789e812d5dba7f5c143764b1b6905612f1830609d1")},
                .nChainTx = 111,
                .blockhash = uint256S("0x696e92821f65549c7ee134edceeeeaaa4105647a3c4fd9f298c0aec0ab50425c")
            },
            {
                // For use by test/functional/feature_assumeutxo.py
                .height = 299,
                .hash_serialized = AssumeutxoHash{uint256S("0xa4bf3407ccb2cc0145c49ebba8fa91199f8a3903daf0883875941497d2493c27")},
                .nChainTx = 334,
                .blockhash = uint256S("0x3bb7ce5eba0be48939b7a521ac1ba9316afee2c7bada3a0cca24188e6d7d96c0")
            },
        };

        chainTxData = ChainTxData{
            0,
            0,
            0
        };

        base58Prefixes[PUBKEY_ADDRESS] = std::vector<unsigned char>(1,111);
        base58Prefixes[SCRIPT_ADDRESS] = std::vector<unsigned char>(1,196);
        base58Prefixes[SECRET_KEY] =     std::vector<unsigned char>(1,239);
        base58Prefixes[EXT_PUBLIC_KEY] = {0x04, 0x35, 0x87, 0xCF};
        base58Prefixes[EXT_SECRET_KEY] = {0x04, 0x35, 0x83, 0x94};

        bech32_hrp = "bcrt";
    }
};

std::unique_ptr<const CChainParams> CChainParams::SigNet(const SigNetOptions& options)
{
    return std::unique_ptr<const CChainParams>(new SigNetParams(options));
}

std::unique_ptr<const CChainParams> CChainParams::RegTest(const RegTestOptions& options)
{
    return std::unique_ptr<const CChainParams>(new CRegTestParams(options));
}

std::unique_ptr<const CChainParams> CChainParams::Main()
{
    return std::unique_ptr<const CChainParams>(new CMainParams());
}

std::unique_ptr<const CChainParams> CChainParams::TestNet() {
    return std::unique_ptr<const CChainParams>(new CTestNetParams());
}






























