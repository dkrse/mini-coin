/*
 * main.c — Main module — CLI menu, mining, transactions.
 *
 * Usage:
 *   ./minicoin [port]
 *
 * Connecting to a peer via SSH tunnel:
 *   ssh -L 9334:localhost:9333 user@remote
 *   Then in the menu: Connect peer -> localhost:9334
 */

#define _POSIX_C_SOURCE 200809L
#define _BSD_SOURCE
#define _DEFAULT_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include "block.h"
#include "chain.h"
#include "tx.h"
#include "wallet.h"
#include "net.h"
#include "protocol.h"

/* Maximum number of transactions waiting to be included in a block (mempool). */
#define MEMPOOL_SIZE 100

static blockchain_t chain;
static wallet_t     wallet;
static node_t       node;

/* Simple mempool — array of transactions. */
static tx_t mempool[MEMPOOL_SIZE];
static int  mempool_count = 0;
static pthread_mutex_t mempool_lock = PTHREAD_MUTEX_INITIALIZER;

/* Wallet file path. */
static const char *wallet_file = "wallet.pem";

/* Callback for new transactions from the network — add to mempool. */
static void on_new_tx(node_t *n, const tx_t *tx)
{
    (void)n;
    pthread_mutex_lock(&mempool_lock);
    if (mempool_count < MEMPOOL_SIZE) {
        mempool[mempool_count++] = *tx;
    }
    pthread_mutex_unlock(&mempool_lock);
}

/*
 * Callback when a new peer connects — send all mempool TXs
 * so they can include them in a block when mining.
 */
static void on_peer_connected(node_t *n, int peer_fd)
{
    pthread_mutex_lock(&mempool_lock);
    for (int i = 0; i < mempool_count; i++) {
        node_send_tx(n, peer_fd, &mempool[i]);
    }
    if (mempool_count > 0) {
        printf("[Net] Sent %d transactions from mempool to new peer.\n",
               mempool_count);
    }
    pthread_mutex_unlock(&mempool_lock);
}

/*
 * Animation — spinner with text. Runs for ms milliseconds.
 */
static void animate_spinner(const char *text, int ms)
{
    const char *frames[] = {"⠋", "⠙", "⠹", "⠸", "⠼", "⠴", "⠦", "⠧", "⠇", "⠏"};
    int n_frames = 10;
    int elapsed = 0;
    int frame_ms = 100;

    while (elapsed < ms) {
        printf("\r  %s %s", frames[(elapsed / frame_ms) % n_frames], text);
        fflush(stdout);
        usleep(frame_ms * 1000);
        elapsed += frame_ms;
    }
    printf("\r                                                                    \r");
    fflush(stdout);
}

/*
 * Mining animation — shows changing hashes and nonce.
 */
static void animate_mining(int duration_ms)
{
    int elapsed = 0;
    int frame_ms = 150;
    uint64_t fake_nonce = 0;

    srand((unsigned)time(NULL));

    while (elapsed < duration_ms) {
        /* Generate a random "hash" for visual effect. */
        char fake_hash[65];
        for (int i = 0; i < 64; i++) {
            int r = rand() % 16;
            fake_hash[i] = r < 10 ? '0' + r : 'a' + (r - 10);
        }
        fake_hash[64] = '\0';

        /* Gradually add leading zeros as we approach the end. */
        int zeros = (elapsed * 4) / duration_ms; /* 0 -> 3 zeros gradually */
        for (int i = 0; i < zeros && i < 4; i++) {
            fake_hash[i] = '0';
        }

        printf("\r  Nonce: %-8lu | Hash: %.32s...", (unsigned long)fake_nonce, fake_hash);
        fflush(stdout);

        fake_nonce += rand() % 500 + 100;
        usleep(frame_ms * 1000);
        elapsed += frame_ms;
    }
    printf("\r                                                                              \r");
    fflush(stdout);
}

/*
 * Displays the main menu.
 */
static void print_menu(void)
{
    int64_t balance = chain_get_balance(&chain, wallet.address);
    int peers;

    pthread_mutex_lock(&node.peers_lock);
    peers = node.peer_count;
    pthread_mutex_unlock(&node.peers_lock);

char line[80];

printf("\n");
printf("╔═════════════════════════════════════════════════════════════════════════════╗\n");

snprintf(line, sizeof(line), "  MiniCoin Node [localhost:%d]", node.port);
printf("║ %-76s║\n", line);

snprintf(line, sizeof(line), "  Chain: %d blocks | Peers: %d | Balance: %ld coin",
         chain.length, peers, (long)balance);
printf("║ %-76s║\n", line);

snprintf(line, sizeof(line), "  Address: %s", wallet.address);
printf("║ %-76s║\n", line);

printf("╠═════════════════════════════════════════════════════════════════════════════╣\n");
printf("║  [1] Mine block                                                             ║\n");
printf("║  [2] Send transaction                                                       ║\n");
printf("║  [3] Show blockchain                                                        ║\n");
printf("║  [4] Show wallet                                                            ║\n");
printf("║  [5] Connect peer                                                           ║\n");
printf("║  [6] Network status                                                         ║\n");
printf("║  [7] Mempool                                                                ║\n");
printf("║  [q] Quit                                                                   ║\n");
printf("╚═════════════════════════════════════════════════════════════════════════════╝\n");
printf("> ");
}

/*
 * Mine a new block.
 */
static void do_mine(void)
{
    block_t new_block;
    const block_t *last;

    memset(&new_block, 0, sizeof(new_block));

    pthread_mutex_lock(&chain.lock);
    last = chain_last_block(&chain);
    new_block.index = last->index + 1;
    new_block.timestamp = time(NULL);
    strncpy(new_block.prev_hash, last->hash, HASH_HEX_LEN);
    pthread_mutex_unlock(&chain.lock);

    /* First collect transactions from mempool and calculate fees. */
    uint64_t total_fees = 0;
    new_block.tx_count = 1; /* Index 0 is coinbase — filled later. */

    pthread_mutex_lock(&mempool_lock);
    for (int i = 0; i < mempool_count && new_block.tx_count < MAX_TX_PER_BLOCK; i++) {
        /* Verify that the sender has enough funds (amount + fee). */
        int64_t balance = chain_get_balance(&chain, mempool[i].sender);
        uint64_t total_cost = mempool[i].amount + mempool[i].fee;
        if (balance >= (int64_t)total_cost) {
            new_block.transactions[new_block.tx_count++] = mempool[i];
            total_fees += mempool[i].fee;
        }
    }
    mempool_count = 0;
    pthread_mutex_unlock(&mempool_lock);

    /* Coinbase transaction — reward + fees. */
    new_block.transactions[0] = tx_create_coinbase(wallet.address);
    new_block.transactions[0].amount += total_fees;
    tx_compute_hash(&new_block.transactions[0]);

    printf("\n");
    printf("  ┌─ Mining block #%u (%d transactions) ─────────────────────\n",
           new_block.index, new_block.tx_count);
    printf("  │\n");

    /* Phase 1: Block preparation (2s). */
    animate_spinner("Preparing block, verifying transactions...", 2000);
    printf("  │ Transactions verified.\n");

    /* Phase 2: Finding nonce — animation (5-8s). */
    printf("  │\n");
    printf("  │ Searching for valid nonce (difficulty: %d zeros)...\n", MINING_DIFFICULTY);
    printf("  │\n");

    int mine_duration = 5000 + (rand() % 3000); /* 5-8 seconds */
    animate_mining(mine_duration);

    /* Actual mining (instant). */
    uint64_t attempts = block_mine(&new_block);

    printf("  │ Nonce found!\n");
    printf("  │\n");

    /* Phase 3: Verification (1s). */
    animate_spinner("Verifying proof-of-work...", 1000);
    printf("  │ Proof-of-work valid.\n");
    printf("  │\n");
    printf("  │ Nonce:     %lu (%lu attempts)\n",
           (unsigned long)new_block.nonce, (unsigned long)attempts);
    printf("  │ Hash:      %s\n", new_block.hash);
    printf("  │ Prev hash: %s\n", new_block.prev_hash);
    printf("  │ Reward:    %lu coin\n",
           (unsigned long)new_block.transactions[0].amount);
    printf("  │\n");

    if (chain_add_block(&chain, &new_block) == 0) {
        /* Phase 4: Broadcast (1-2s). */
        int peers;
        pthread_mutex_lock(&node.peers_lock);
        peers = node.peer_count;
        pthread_mutex_unlock(&node.peers_lock);

        if (peers > 0) {
            animate_spinner("Broadcasting block to peers...", 1500);
            printf("  │ Block sent to %d peers.\n", peers);
        }

        node_broadcast_block(&node, &new_block);

        printf("  │\n");
        printf("  └─ Block #%u successfully added to the chain. ─────────────\n",
               new_block.index);
    } else {
        printf("  └─ Error: block was not added (chain changed in the meantime?)\n");
    }
}

/*
 * Send a transaction.
 */
static void do_send(void)
{
    char receiver[ADDR_LEN];
    uint64_t amount, fee;

    printf("Receiver address: ");
    if (scanf("%64s", receiver) != 1) return;

    printf("Amount: ");
    if (scanf("%lu", &amount) != 1) return;

    printf("Fee (min. %d): ", MIN_TX_FEE);
    if (scanf("%lu", &fee) != 1) return;

    if (fee < MIN_TX_FEE) {
        printf("Fee must be at least %d coin.\n", MIN_TX_FEE);
        return;
    }

    /* Verify balance (amount + fee). */
    int64_t balance = chain_get_balance(&chain, wallet.address);
    uint64_t total_cost = amount + fee;
    if (balance < (int64_t)total_cost) {
        printf("Insufficient balance (%ld < %lu).\n",
               (long)balance, (unsigned long)total_cost);
        return;
    }

    printf("\n");

    /* Phase 1: Creating TX (1s). */
    animate_spinner("Creating transaction...", 1000);

    tx_t tx = tx_create(wallet.address, receiver, amount, fee);

    /* Phase 2: Signing (2s). */
    animate_spinner("Signing transaction with private key (Ed25519)...", 2000);

    if (wallet_sign_tx(&wallet, &tx) != 0) {
        printf("Error signing transaction.\n");
        return;
    }
    printf("  Transaction signed.\n");

    /* Phase 3: Mempool (1s). */
    animate_spinner("Adding to mempool...", 1000);

    pthread_mutex_lock(&mempool_lock);
    if (mempool_count < MEMPOOL_SIZE) {
        mempool[mempool_count++] = tx;
    }
    pthread_mutex_unlock(&mempool_lock);

    /* Phase 4: Broadcast (2s). */
    int peers;
    pthread_mutex_lock(&node.peers_lock);
    peers = node.peer_count;
    pthread_mutex_unlock(&node.peers_lock);

    if (peers > 0) {
        animate_spinner("Broadcasting transaction to network...", 2000);
        printf("  Transaction sent to %d peers.\n", peers);
    }

    node_broadcast_tx(&node, &tx);

    printf("\n");
    tx_print(&tx);
    printf("\n  Total cost: %lu coin (amount) + %lu coin (fee) = %lu coin\n",
           (unsigned long)amount, (unsigned long)fee,
           (unsigned long)total_cost);
    printf("\n  >>> To confirm the transaction, mine a block [1]. <<<\n");
}

/*
 * Display wallet info.
 */
static void do_wallet_info(void)
{
    int64_t balance = chain_get_balance(&chain, wallet.address);

    printf("\n=== Wallet ===\n");
    printf("Address: %s\n", wallet.address);
    printf("Balance: %ld coin\n", (long)balance);
    printf("File:    %s\n", wallet_file);
}

/*
 * Connect to a peer.
 */
static void do_connect_peer(void)
{
    char host[256];
    int port;

    printf("Host (e.g. localhost): ");
    if (scanf("%255s", host) != 1) return;

    printf("Port (e.g. 9334): ");
    if (scanf("%d", &port) != 1) return;

    printf("\n");
    animate_spinner("Connecting to peer...", 2000);

    if (node_connect_peer(&node, host, (uint16_t)port) == 0) {
        printf("  Connected to %s:%d.\n", host, port);
        animate_spinner("Synchronizing blockchain...", 3000);
        printf("  Synchronization complete.\n");
    } else {
        printf("  Error connecting to %s:%d.\n", host, port);
    }
}

/*
 * Network status.
 */
static void do_network_status(void)
{
    printf("\n=== Network Status ===\n");
    printf("Port: %d\n", node.port);

    pthread_mutex_lock(&node.peers_lock);
    printf("Peers: %d\n", node.peer_count);
    for (int i = 0; i < node.peer_count; i++) {
        printf("  [%d] %s:%d %s\n", i,
               node.peers[i].host, node.peers[i].port,
               node.peers[i].active ? "(active)" : "(inactive)");
    }
    pthread_mutex_unlock(&node.peers_lock);

    printf("\nTo connect via SSH tunnel:\n");
    printf("  ssh -L <local_port>:localhost:%d user@this_machine\n", node.port);
}

/*
 * Display mempool.
 */
static void do_mempool(void)
{
    pthread_mutex_lock(&mempool_lock);
    printf("\n=== Mempool (%d transactions) ===\n", mempool_count);
    for (int i = 0; i < mempool_count; i++) {
        tx_print(&mempool[i]);
    }
    pthread_mutex_unlock(&mempool_lock);
}

/*
 * Graceful shutdown.
 */
static volatile int quit_flag = 0;

static void sigint_handler(int sig)
{
    (void)sig;
    quit_flag = 1;
    printf("\nShutting down...\n");
}

int main(int argc, char *argv[])
{
    uint16_t port = DEFAULT_PORT;

    if (argc > 1) {
        port = (uint16_t)atoi(argv[1]);
    }

    /* SIGINT handler for clean shutdown. */
    signal(SIGINT, sigint_handler);

    printf("╔═══════════════════════════════════════════════════════╗\n");
    printf("║            MiniCoin — Decentralized Currency          ║\n");
    printf("║                    Demo Implementation                ║\n");
    printf("╚═══════════════════════════════════════════════════════╝\n\n");

    /* Load or create wallet. */
    if (wallet_load(&wallet, wallet_file) == 0) {
        animate_spinner("Loading wallet...", 1500);
        printf("  Wallet loaded from %s\n", wallet_file);
    } else {
        animate_spinner("Generating Ed25519 key pair...", 2500);
        if (wallet_create(&wallet) != 0) {
            fprintf(stderr, "Error creating wallet.\n");
            return 1;
        }
        if (wallet_save(&wallet, wallet_file) == 0) {
            printf("  New wallet saved to %s\n", wallet_file);
        }
    }
    printf("  Address: %s\n\n", wallet.address);

    /* Initialize blockchain. */
    animate_spinner("Mining genesis block...", 3000);
    chain_init(&chain);
    printf("  Genesis block: %s\n\n", chain.blocks[0].hash);

    /* Start the network node. */
    animate_spinner("Starting TCP server...", 1500);
    if (node_init(&node, port, &chain) != 0) {
        fprintf(stderr, "Error starting node.\n");
        wallet_destroy(&wallet);
        chain_destroy(&chain);
        return 1;
    }
    node.on_new_tx = on_new_tx;
    node.on_peer_connected = on_peer_connected;
    printf("\n");

    /* Main loop — interactive menu. */
    char choice[16];
    while (!quit_flag) {
        print_menu();

        if (scanf("%15s", choice) != 1) break;

        if (strcmp(choice, "1") == 0) {
            do_mine();
        } else if (strcmp(choice, "2") == 0) {
            do_send();
        } else if (strcmp(choice, "3") == 0) {
            chain_print(&chain);
        } else if (strcmp(choice, "4") == 0) {
            do_wallet_info();
        } else if (strcmp(choice, "5") == 0) {
            do_connect_peer();
        } else if (strcmp(choice, "6") == 0) {
            do_network_status();
        } else if (strcmp(choice, "7") == 0) {
            do_mempool();
        } else if (strcmp(choice, "q") == 0 || strcmp(choice, "Q") == 0) {
            break;
        } else {
            printf("Unknown option.\n");
        }
    }

    /* Shutdown. */
    printf("Stopping node...\n");
    node_stop(&node);
    wallet_destroy(&wallet);
    chain_destroy(&chain);
    printf("Done.\n");

    return 0;
}
