/*
 * block.h — Block definition and functions for hashing/mining.
 *
 * A block contains an index, timestamp, list of transactions, previous
 * block hash, nonce, and resulting hash. Mining searches for a nonce
 * such that the hash starts with the required number of leading zeros (difficulty).
 */

#ifndef BLOCK_H
#define BLOCK_H

#include <stdint.h>
#include <time.h>
#include "tx.h"

/* Maximum number of transactions per block. */
#define MAX_TX_PER_BLOCK 10

/* SHA-256 hash length as hex string (64 chars + '\0'). */
#define HASH_HEX_LEN 65

/* Difficulty — how many leading zeros the block hash must have. */
#define MINING_DIFFICULTY 2

typedef struct block {
    uint32_t    index;
    time_t      timestamp;
    tx_t        transactions[MAX_TX_PER_BLOCK];
    int         tx_count;
    char        prev_hash[HASH_HEX_LEN];
    uint64_t    nonce;
    char        hash[HASH_HEX_LEN];
} block_t;

/*
 * Computes the SHA-256 hash of the block from its contents (excluding the hash field).
 * The result is written to out_hash (must have at least HASH_HEX_LEN bytes).
 */
void block_compute_hash(const block_t *block, char *out_hash);

/*
 * Mines the block — searches for a nonce where the hash starts with
 * MINING_DIFFICULTY leading zeros. Fills block->nonce and block->hash.
 * Returns the number of attempts.
 */
uint64_t block_mine(block_t *block);

/*
 * Validates whether the block hash is valid (starts with the required
 * number of zeros and matches the block contents).
 */
int block_validate(const block_t *block);

/*
 * Creates the genesis block (index 0, no transactions, prev_hash all zeros).
 */
block_t block_create_genesis(void);

/*
 * Prints the block to stdout in a readable format.
 */
void block_print(const block_t *block);

#endif /* BLOCK_H */
