/*
 * wallet.h — Wallet — key generation and transaction signing.
 *
 * Uses Ed25519 via OpenSSL for key pair generation,
 * signing, and verification of transactions.
 */

#ifndef WALLET_H
#define WALLET_H

#include <openssl/evp.h>
#include "tx.h"

typedef struct wallet {
    EVP_PKEY    *keypair;            /* Ed25519 key pair. */
    char        address[ADDR_LEN];   /* Hex-encoded public key (truncated). */
} wallet_t;

/*
 * Creates a new wallet — generates an Ed25519 key pair.
 * Returns 0 on success, -1 on error.
 */
int wallet_create(wallet_t *wallet);

/*
 * Releases wallet resources.
 */
void wallet_destroy(wallet_t *wallet);

/*
 * Signs a transaction with the wallet's private key.
 * Writes the signature to tx->signature.
 * Returns 0 on success, -1 on error.
 */
int wallet_sign_tx(const wallet_t *wallet, tx_t *tx);

/*
 * Verifies a transaction signature using the sender's public key.
 * Returns 0 if the signature is valid, -1 if not.
 */
int wallet_verify_tx(const tx_t *tx);

/*
 * Saves the wallet to a file (PEM format).
 */
int wallet_save(const wallet_t *wallet, const char *path);

/*
 * Loads the wallet from a file.
 */
int wallet_load(wallet_t *wallet, const char *path);

#endif /* WALLET_H */
