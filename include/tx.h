/*
 * tx.h — Transactions and simplified UTXO model.
 *
 * Each transaction has a sender, receiver, amount, and signature.
 * A coinbase transaction (mining reward) has an empty sender.
 */

#ifndef TX_H
#define TX_H

#include <stdint.h>

/* Maximum address length (hex-encoded public key, truncated). */
#define ADDR_LEN 65

/* Maximum signature length (hex-encoded). */
#define SIG_LEN 129

/* Special address for coinbase transactions. */
#define COINBASE_ADDR "COINBASE"

/* Block mining reward. */
#define MINING_REWARD 50

/* Minimum transaction fee. */
#define MIN_TX_FEE 1

typedef struct tx {
    char        sender[ADDR_LEN];
    char        receiver[ADDR_LEN];
    uint64_t    amount;
    uint64_t    fee;             /* Transaction fee for the miner. */
    char        signature[SIG_LEN];
    char        tx_hash[65];     /* SHA-256 transaction hash. */
} tx_t;

/*
 * Computes the transaction hash from its contents (sender, receiver, amount).
 * The result is written to tx->tx_hash.
 */
void tx_compute_hash(tx_t *tx);

/*
 * Creates a coinbase transaction (reward for the miner).
 */
tx_t tx_create_coinbase(const char *miner_addr);

/*
 * Creates a regular transaction. Signature is added later via wallet.
 */
tx_t tx_create(const char *sender, const char *receiver, uint64_t amount,
               uint64_t fee);

/*
 * Prints the transaction to stdout.
 */
void tx_print(const tx_t *tx);

#endif /* TX_H */
