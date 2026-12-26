// Copyright (c) 2009-2010 Satoshi Nakamoto
// Copyright (c) 2009-2022 The Bitcoin Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef BITCOIN_CONSENSUS_PARAMS_H
#define BITCOIN_CONSENSUS_PARAMS_H

#include <uint256.h>

#include <chrono>
#include <limits>
#include <map>
#include <vector>

namespace Consensus {

/**
 * A buried deployment is one where the height of the activation has been hardcoded into
 * the client implementation long after the consensus change has activated. See BIP 90.
 */
enum BuriedDeployment : int16_t {
    // buried deployments get negative values to avoid overlap with DeploymentPos
    DEPLOYMENT_HEIGHTINCB = std::numeric_limits<int16_t>::min(),
    DEPLOYMENT_CLTV,
    DEPLOYMENT_DERSIG,
    DEPLOYMENT_CSV,
    DEPLOYMENT_SEGWIT,
};
constexpr bool ValidDeployment(BuriedDeployment dep) { return dep <= DEPLOYMENT_SEGWIT; }

enum DeploymentPos : uint16_t {
    DEPLOYMENT_TESTDUMMY,
    DEPLOYMENT_TAPROOT, // Deployment of Schnorr/Taproot (BIPs 340-342)
    // NOTE: Also add new deployments to VersionBitsDeploymentInfo in deploymentinfo.cpp
    MAX_VERSION_BITS_DEPLOYMENTS
};
constexpr bool ValidDeployment(DeploymentPos dep) { return dep < MAX_VERSION_BITS_DEPLOYMENTS; }

/**
 * Struct for each individual consensus rule change using BIP9.
 */
struct BIP9Deployment {
    /** Bit position to select the particular bit in nVersion. */
    int bit{28};
    /** Start MedianTime for version bits miner confirmation. Can be a date in the past */
    int64_t nStartTime{NEVER_ACTIVE};
    /** Timeout/expiry MedianTime for the deployment attempt. */
    int64_t nTimeout{NEVER_ACTIVE};
    /** If lock in occurs, delay activation until at least this block
     *  height.  Note that activation will only occur on a retarget
     *  boundary.
     */
    int min_activation_height{0};

    /** Constant for nTimeout very far in the future. */
    static constexpr int64_t NO_TIMEOUT = std::numeric_limits<int64_t>::max();

    /** Special value for nStartTime indicating that the deployment is always active.
     *  This is useful for testing, as it means tests don't need to deal with the activation
     *  process (which takes at least 3 BIP9 intervals). Only tests that specifically test the
     *  behaviour during activation cannot use this. */
    static constexpr int64_t ALWAYS_ACTIVE = -1;

    /** Special value for nStartTime indicating that the deployment is never active.
     *  This is useful for integrating the code changes for a new feature
     *  prior to deploying it on some or all networks. */
    static constexpr int64_t NEVER_ACTIVE = -2;
};

/**
 * Parameters that influence chain consensus.
 */
struct Params {
    uint256 hashGenesisBlock;
    int nSubsidyHalvingInterval;
    /**
     * Hashes of blocks that
     * - are known to be consensus valid, and
     * - buried in the chain, and
     * - fail if the default script verify flags are applied.
     */
    std::map<uint256, uint32_t> script_flag_exceptions;
    /** Block height and hash at which BIP34 becomes active */
    int BIP34Height;
    uint256 BIP34Hash;
    /** Block height at which BIP65 becomes active */
    int BIP65Height;
    /** Block height at which BIP66 becomes active */
    int BIP66Height;
    /** Block height at which CSV (BIP68, BIP112 and BIP113) becomes active */
    int CSVHeight;
    /** Block height at which Segwit (BIP141, BIP143 and BIP147) becomes active.
     * Note that segwit v0 script rules are enforced on all blocks except the
     * BIP 16 exception blocks. */
    int SegwitHeight;
    /** Don't warn about unknown BIP 9 activations below this height.
     * This prevents us from warning about the CSV and segwit activations. */
    int MinBIP9WarningHeight;
    /**
     * Minimum blocks including miner confirmation of the total of 2016 blocks in a retargeting period,
     * (nPowTargetTimespan / nPowTargetSpacing) which is also used for BIP9 deployments.
     * Examples: 1916 for 95%, 1512 for testchains.
     */
    uint32_t nRuleChangeActivationThreshold;
    uint32_t nMinerConfirmationWindow;
    BIP9Deployment vDeployments[MAX_VERSION_BITS_DEPLOYMENTS];
    /** Proof of work parameters */
    uint256 powLimit;
    bool fPowAllowMinDifficultyBlocks;
    bool fPowNoRetargeting;
    int64_t nPowTargetSpacing;
    int64_t nPowTargetTimespan;
    /** Bitcoboost: retarget veloce iniziale per stabilizzare la difficolta nei primi blocchi.
     * Per i primi nFastRetargetUntilHeight blocchi, retargeta ogni nFastRetargetPeriod blocchi
     * invece dei DifficultyAdjustmentInterval() standard. */
    int64_t nFastRetargetPeriod;
    int64_t nFastRetargetUntilHeight;
    /** Bitcoboost LWMA: difficolta ricalcolata a OGNI blocco.
     *  nLwmaTime  = attivazione a DATA (median-time-past >= nLwmaTime). 0 = non usata.
     *  nLwmaHeight= attivazione ad ALTEZZA (usata nelle prove) e soglia da cui rilassare
     *               il controllo anti-DoS di headerssync (che ha solo l'altezza). 0 = non usata.
     *  nLwmaWindow= quanti blocchi guarda la media pesata. */
    int64_t nLwmaTime{0};
    int64_t nLwmaHeight{0};
    int64_t nLwmaWindow{90};
    /** Bitcoboost 1.2.0 — discesa d'emergenza: se dal blocco precedente all'orario del blocco nuovo sono passati almeno
     *  nEmergenzaAttesa secondi, il target LWMA raddoppia per ogni attesa trascorsa (livello = trascorso/attesa, al massimo
     *  nEmergenzaLivelloMax). nEmergenzaHeight = altezza di attivazione (0 = spenta). */
    int64_t nEmergenzaHeight{0};
    int64_t nEmergenzaAttesa{7200};
    int64_t nEmergenzaLivelloMax{5};
    /** [1.3.0] Da questa altezza il tempo fermo si conta togliendo MAX_FUTURE_BLOCK_TIME (un blocco datato 2 ore avanti non
     *  ottiene piu' lo sconto) e i nBits devono essere esattamente quelli del livello: la regola e' piu' stretta della 1.2.0, mai piu'
     *  larga (0 = spenta). */
    int64_t nEmergenzaCorrettaHeight{0};
    /** [1.3.0] Limite ai riordini profondi: un nodo non lascia la catena attiva per una concorrente che si biforca SOTTO il suo
     *  blocco finalizzato (antenato della punta a profondita' >= nMaxReorgDepth, in catena da >= nFinalizationDelay), quando la punta ha
     *  altezza >= nMaxReorgDepthHeight. Il limite effettivo e' quindi di qualche blocco oltre nMaxReorgDepth
     *  (nMaxReorgDepth 0 o nMaxReorgDepthHeight 0 = regola spenta). Stessa famiglia della «rolling checkpoint» di Bitcoin Cash. */
    int nMaxReorgDepth{0};
    int64_t nMaxReorgDepthHeight{0};
    /** [1.3.0] Ritardo di finalizzazione in secondi (come -finalizationdelay di Bitcoin ABC, ma misurato dal COLLEGAMENTO alla
     *  catena attiva, non dall'arrivo dell'intestazione): il blocco a profondita' nMaxReorgDepth diventa «finalizzato» solo se e' in catena
     *  da almeno nFinalizationDelay secondi e il nodo e' acceso da altrettanto; se e' troppo giovane si prova il precedente. Sotto il
     *  finalizzato non si riordina mai. 0 = finalizzazione immediata (solo per i test). */
    int64_t nFinalizationDelay{7200};
    std::chrono::seconds PowTargetSpacing() const
    {
        return std::chrono::seconds{nPowTargetSpacing};
    }
    int64_t DifficultyAdjustmentInterval() const { return nPowTargetTimespan / nPowTargetSpacing; }
    /** The best chain should have at least this much work */
    uint256 nMinimumChainWork;
    /** By default assume that the signatures in ancestors of this block are valid */
    uint256 defaultAssumeValid;

    /**
     * If true, witness commitments contain a payload equal to a Bitcoin Script solution
     * to the signet challenge. See BIP325.
     */
    bool signet_blocks{false};
    std::vector<uint8_t> signet_challenge;

    int DeploymentHeight(BuriedDeployment dep) const
    {
        switch (dep) {
        case DEPLOYMENT_HEIGHTINCB:
            return BIP34Height;
        case DEPLOYMENT_CLTV:
            return BIP65Height;
        case DEPLOYMENT_DERSIG:
            return BIP66Height;
        case DEPLOYMENT_CSV:
            return CSVHeight;
        case DEPLOYMENT_SEGWIT:
            return SegwitHeight;
        } // no default case, so the compiler can warn about missing cases
        return std::numeric_limits<int>::max();
    }
};

} // namespace Consensus

#endif // BITCOIN_CONSENSUS_PARAMS_H
