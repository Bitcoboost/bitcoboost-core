// Copyright (c) 2009-2010 Satoshi Nakamoto
// Copyright (c) 2009-2022 The Bitcoin Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef BITCOIN_POW_H
#define BITCOIN_POW_H

#include <consensus/params.h>

#include <stdint.h>

class CBlockHeader;
class CBlockIndex;
class uint256;

unsigned int GetNextWorkRequired(const CBlockIndex* pindexLast, const CBlockHeader *pblock, const Consensus::Params&);
/** Bitcoboost 1.2.0: livello della discesa d'emergenza (0 = nessuna) per il blocco che segue pindexLast, dato l'orario del blocco nuovo. */
/** [1.3.0] Blocco rifiutato solo per la correzione dello sconto: con la regola della 1.2.0 andrebbe bene. Da chiamare dopo un rifiuto. */
bool BBSoloRegolaVecchia(const CBlockIndex* pindexLast, const CBlockHeader& block, const Consensus::Params&);
int BBLivelloEmergenza(const CBlockIndex* pindexLast, int64_t nTimeBlocco, const Consensus::Params&);
/** Bitcoboost 1.2.0: i nBits del blocco sono ammessi? (uguali ai richiesti, oppure un livello d'emergenza indietro) */
bool BBNBitsAmmessi(const CBlockIndex* pindexLast, const CBlockHeader& block, const Consensus::Params&);
unsigned int CalculateNextWorkRequired(const CBlockIndex* pindexLast, int64_t nFirstBlockTime, const Consensus::Params&);

/** Check whether a block hash satisfies the proof-of-work requirement specified by nBits */
bool CheckProofOfWork(uint256 hash, unsigned int nBits, const Consensus::Params&);

/**
 * Return false if the proof-of-work requirement specified by new_nbits at a
 * given height is not possible, given the proof-of-work on the prior block as
 * specified by old_nbits.
 *
 * This function only checks that the new value is within a factor of 4 of the
 * old value for blocks at the difficulty adjustment interval, and otherwise
 * requires the values to be the same.
 *
 * Always returns true on networks where min difficulty blocks are allowed,
 * such as regtest/testnet.
 */
bool PermittedDifficultyTransition(const Consensus::Params& params, int64_t height, uint32_t old_nbits, uint32_t new_nbits);

#endif // BITCOIN_POW_H
