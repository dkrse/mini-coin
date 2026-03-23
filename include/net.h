/*
 * net.h — Network layer — TCP server/client for communication between nodes.
 *
 * Each node runs as a TCP server and also connects to other peers.
 * Messages are sent as JSON terminated by newline '\n'.
 * Connections between nodes are tunneled via SSH.
 */

#ifndef NET_H
#define NET_H

#include <stdint.h>
#include <pthread.h>
#include "chain.h"

/* Default port for the node. */
#define DEFAULT_PORT 9333

/* Maximum number of connected peers. */
#define MAX_PEERS 16

/* Maximum message size (bytes). */
#define MAX_MSG_SIZE (1024 * 1024)

/* Network message types. */
typedef enum {
    MSG_NEW_BLOCK,      /* New mined block. */
    MSG_NEW_TX,         /* New transaction. */
    MSG_REQUEST_CHAIN,  /* Request for the entire blockchain. */
    MSG_CHAIN_RESPONSE, /* Response with the entire blockchain. */
    MSG_PEER_LIST,      /* List of known peers. */
    MSG_PING,           /* Connection check. */
    MSG_PONG            /* Ping response. */
} msg_type_t;

typedef struct peer {
    int         fd;         /* Socket file descriptor. */
    char        host[256];  /* Hostname/IP. */
    uint16_t    port;       /* Port. */
    int         active;     /* Whether the connection is active. */
    pthread_t   thread;     /* Thread for reading messages from the peer. */
} peer_t;

typedef struct node {
    uint16_t        port;
    int             server_fd;
    peer_t          peers[MAX_PEERS];
    int             peer_count;
    blockchain_t    *chain;     /* Pointer to the shared blockchain. */
    pthread_mutex_t peers_lock;
    volatile int    running;    /* Shutdown flag. */
    pthread_t       accept_thread;

    /* Callback — called when a new block or transaction arrives. */
    void (*on_new_block)(struct node *node, const block_t *block);
    void (*on_new_tx)(struct node *node, const tx_t *tx);

    /*
     * Mempool synchronization callback — called when a peer connects.
     * The function should send all mempool TXs to the new peer.
     * Parameters: node, peer file descriptor.
     */
    void (*on_peer_connected)(struct node *node, int peer_fd);
} node_t;

/*
 * Initializes the node and starts the TCP server on the given port.
 * Returns 0 on success, -1 on error.
 */
int node_init(node_t *node, uint16_t port, blockchain_t *chain);

/*
 * Stops the node — closes all connections.
 */
void node_stop(node_t *node);

/*
 * Connects to a peer at the given host and port.
 * Returns 0 on success, -1 on error.
 */
int node_connect_peer(node_t *node, const char *host, uint16_t port);

/*
 * Sends a new block to all connected peers.
 */
void node_broadcast_block(node_t *node, const block_t *block);

/*
 * Sends a new transaction to all connected peers.
 */
void node_broadcast_tx(node_t *node, const tx_t *tx);

/*
 * Requests the entire blockchain from a peer (for synchronization).
 */
void node_request_chain(node_t *node, int peer_idx);

/*
 * Sends a transaction to a specific peer (by fd).
 */
void node_send_tx(node_t *node, int peer_fd, const tx_t *tx);

#endif /* NET_H */
