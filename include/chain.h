/*
 * chain.h — Blockchain — linked list of blocks with validation and consensus.
 *
 * The blockchain stores the entire chain of blocks. It supports adding new
 * blocks, validating the entire chain, and replacing it with a longer valid
 * chain (longest chain wins).
 */

#ifndef CHAIN_H
#define CHAIN_H

#include <pthread.h>
#include "block.h"

/* Maximum number of blocks in the chain (static array for simplicity). */
#define MAX_BLOCKS 10000

typedef struct blockchain {
    block_t     blocks[MAX_BLOCKS];
    int         length;
    pthread_mutex_t lock; /* Protection for concurrent access (mining vs. network). */
} blockchain_t;

/*
 * Initializes the blockchain with the genesis block.
 */
void chain_init(blockchain_t *chain);

/*
 * Releases blockchain resources (mutex).
 */
void chain_destroy(blockchain_t *chain);

/*
 * Returns a pointer to the last block in the chain.
 */
const block_t *chain_last_block(const blockchain_t *chain);

/*
 * Adds a new block to the chain. The block must be valid and follow
 * the last block. Returns 0 on success, -1 on error.
 * Thread-safe (locks mutex).
 */
int chain_add_block(blockchain_t *chain, const block_t *block);

/*
 * Validates the entire blockchain from the genesis block.
 * Returns 0 if valid, -1 if not.
 */
int chain_validate(const blockchain_t *chain);

/*
 * Calculates the balance of a given address by scanning all transactions.
 */
int64_t chain_get_balance(const blockchain_t *chain, const char *addr);

/*
 * Replaces the local chain with another one if it is longer and valid.
 * Returns 0 if replaced, -1 if not.
 * Thread-safe.
 */
int chain_replace(blockchain_t *chain, const blockchain_t *other);

/*
 * Prints the entire blockchain to stdout.
 */
void chain_print(const blockchain_t *chain);

#endif /* CHAIN_H */
