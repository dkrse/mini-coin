# MiniCoin Architecture

## Overview

MiniCoin is a simplified implementation of a decentralized cryptocurrency inspired by Bitcoin.
Each node is a standalone process running in a terminal. Nodes connect to each other
via TCP (directly on LAN or via VPN such as Tailscale/WireGuard) and form a peer-to-peer network.

## System Layers

```mermaid
block-beta
    columns 1
    CLI["CLI Menu (main.c)\nUser interface, animations"]
    Wallet["Wallet (wallet.c)\nEd25519 keys, transaction signing"]
    Blockchain["Blockchain (chain.c)\nChain of blocks, validation, consensus"]

    columns 2
    Block["Block (block.c)\nSHA-256, mining"]
    Transaction["Transaction (tx.c)\nUTXO, fees"]

    columns 1
    Network["Network (net.c)\nTCP server/client, peer management"]
    Protocol["Protocol (protocol.c)\nJSON serialization/deserialization of messages"]
```

## Modules

### main.c — Main Module

- Interactive CLI menu with animations (spinner, mining visualization)
- Manages the application lifecycle (wallet, chain, node)
- Mempool is an array of pending transactions protected by a mutex
- Callbacks for network events (new TX, peer connection)
- Ties all modules together

### block.c / block.h — Block

- **Block structure**: index, timestamp, transactions, prev_hash, nonce, hash
- **Hashing**: SHA-256 via OpenSSL (`EVP_DigestInit/Update/Final`)
- **Mining**: brute-force search for nonce where hash starts with `MINING_DIFFICULTY` zeros
- **Validation**: verifies that the hash matches the contents and meets difficulty

### chain.c / chain.h — Blockchain

- **Storage**: static array of blocks (max 10,000)
- **Thread-safety**: `pthread_mutex_t` protects against concurrent access (mining vs. network)
- **Adding blocks**: validates index, prev_hash, and hash; duplicate blocks are silently ignored
- **Consensus**: longest valid chain wins (`chain_replace`)
- **Balance**: computed by scanning all transactions (amount + fee)

### tx.c / tx.h — Transactions

- **Regular transaction**: sender, receiver, amount, fee, signature, tx_hash
- **Coinbase transaction**: special TX with sender "COINBASE", reward + fees
- **Hash**: SHA-256 of (sender + receiver + amount + fee)
- **Fees**: minimum fee is 1 coin, miner collects fees from all TXs in the block

### wallet.c / wallet.h — Wallet

- **Key pair**: Ed25519 via OpenSSL
- **Address**: hex-encoded public key (64 characters)
- **Signing**: Ed25519 signature of tx_hash
- **Verification**: reconstruction of public key from the sender's address
- **Persistence**: PEM file (`wallet.pem`)

### net.c / net.h — Network

- **TCP server**: listens on a port, accepts connections
- **Peer management**: max 16 peers, each has its own thread
- **Broadcast**: new blocks and transactions are sent to all peers
  - Block is not forwarded back to the sender (loop prevention)
- **Synchronization on connection**:
  - Both nodes request each other's chain (REQUEST_CHAIN)
  - Mempool is synchronized, new peer receives all pending TXs
- **Messages**: JSON terminated by newline, read byte by byte

### protocol.c / protocol.h — Protocol

- **Format**: single-line JSON `{"type": <int>, "payload": <json>}\n`
- **Message types**: NEW_BLOCK, NEW_TX, REQUEST_CHAIN, CHAIN_RESPONSE, PING, PONG
- **JSON parsing**: manual (no external library), counting nested brackets
- **Serialization**: blocks, transactions, entire blockchain

## Data Flow

### Block Mining

```mermaid
flowchart TD
    A["[1] Mine block"] --> B["Create new block\nindex = last + 1\nprev_hash = last.hash"]
    B --> C["Collect TXs from mempool\nCalculate fees"]
    C --> D["Create coinbase TX\n(reward 50 + fees)"]
    D --> E["Mining: nonce++\nuntil SHA-256 starts with '00'"]
    E --> F["Block added to chain"]
    F --> G["Broadcast to peers"]
```

### Sending a Transaction

```mermaid
flowchart TD
    A["Enter receiver, amount, fee"] --> B{"balance ≥ amount + fee?"}
    B -- NO --> C["Insufficient balance"]
    B -- YES --> D["Create TX + Ed25519 signature"]
    D --> E["Add to mempool"]
    E --> F["Broadcast to peers"]
    F --> G["TX waits in mempool\nuntil a miner includes it in a block"]
```

### Peer Connection

```mermaid
sequenceDiagram
    participant A as Node A
    participant B as Node B (new)

    B->>A: TCP connect
    A->>B: REQUEST_CHAIN
    B->>A: REQUEST_CHAIN
    A->>B: CHAIN_RESPONSE
    B->>A: CHAIN_RESPONSE

    Note over A,B: Longer valid chain wins

    A->>B: NEW_TX (mempool TX #1)
    A->>B: NEW_TX (mempool TX #2)

    Note over B: Has blockchain + pending TXs\nCan mine and confirm
```

### Mempool Synchronization

The mempool is local to each node. So that a new node can mine and confirm
pending transactions, it receives all TXs from the peer's mempool upon connection.

Without this synchronization, a new node would not know about unconfirmed transactions
and a mined block would contain only the coinbase reward.

## Important Rules

### Transactions Do Not Confirm Themselves

After sending, a transaction only exists in the mempool. Until someone mines a block
and includes it, balances do not change. The fee incentivizes miners to confirm TXs.

### Offline Mining

Mining offline is technically possible. But after connecting to the network, your chain
will likely be replaced by the network's longer chain → your offline blocks disappear.
In real Bitcoin it works the same way — one computer cannot outperform the entire network.

### Single Connection Path

Between two nodes there should be only **one TCP connection**. Connecting
via two different paths (e.g., LAN and VPN simultaneously) causes duplicate messages.

## Security Mechanisms

| Mechanism | Implementation |
|-----------|----------------|
| **Proof of Work** | Block hash must start with N zeros |
| **Digital signature** | Ed25519 signature on every transaction |
| **Chain validation** | Every block verifies prev_hash and hash |
| **Double-spending** | UTXO validation when including TX in a block |
| **Longest chain** | Consensus — longest valid chain wins |
| **Thread-safety** | Mutexes on blockchain and mempool |

## What MiniCoin Lacks (That Real Bitcoin Has)

### Merkle Tree

In Bitcoin, transactions are hashed into a tree structure. Advantage: to verify
a single transaction you don't need to download the entire block, just a few hashes (Merkle proof).
Important for mobile wallets (SPV clients). MiniCoin concatenates TX hashes directly.

### Bitcoin Script

In Bitcoin, a transaction contains a small program defining spending conditions:
multisig (2 of 3 signatures), timelock (spending only after a certain time), hash lock (Lightning Network).
MiniCoin only has simple "sender → receiver" with a single signature.

### Other Simplifications

- **Difficulty**: fixed 2 zeros (not dynamic)
- **Halving**: not implemented (reward is always 50)
- **UTXO model**: simplified (balance is computed by scanning the entire chain)
- **Mempool**: simple array, not a priority queue by fee
- **Peer discovery**: manual connection, no DNS seeds
