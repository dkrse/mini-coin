# MiniCoin – Algorithms and Principles

## Contents

1. [How Mining Works in Bitcoin](#how-mining-works-in-bitcoin)
2. [Proof of Work](#proof-of-work)
3. [Implementation in MiniCoin](#implementation-in-minicoin)
4. [Block Structure](#block-structure)
5. [Transactions](#transactions)
6. [Blockchain Validation](#blockchain-validation)
7. [Consensus – Longest Chain Wins](#consensus--longest-chain-wins)
8. [Wallet and Digital Signatures](#wallet-and-digital-signatures)
9. [P2P Network](#p2p-network)
10. [MiniCoin vs Bitcoin Comparison](#minicoin-vs-bitcoin-comparison)

---

## How Mining Works in Bitcoin

Bitcoin is a decentralized digital currency that operates without a central authority (bank). To allow the network to securely record transactions without a trusted intermediary, it uses a mechanism called **Proof of Work**.

### Why Does Mining Take So Long on Purpose?

Mining is **intentionally computationally expensive**. This is not a bug, it is a key feature of the system:

1. **Security**: If it were easy to create a new block, an attacker could quickly create an alternative version of the blockchain and rewrite transaction history (a so-called double-spending attack). Because creating a block requires an enormous amount of computational work, an attacker would need to control the majority of the computational power of the entire network.

2. **Rate regulation**: Bitcoin automatically adjusts mining difficulty so that a new block is created approximately **every 10 minutes**. This ensures that blocks are not created too quickly (which would cause chaos in the network) or too slowly (which would slow down transaction processing).

3. **Fair coin distribution**: New bitcoins are created as a reward for mining. Slow and predictable block production ensures controlled currency emission.

### How Mining Works Step by Step

```mermaid
flowchart TD
    A[1. Miner collects unprocessed transactions] --> B[2. Creates a candidate block]
    B --> C[3. Picks a NONCE value]
    C --> D[4. Computes SHA-256 hash of the block]
    D --> E{5. Does hash meet target?<br/>Starts with N zeros?}
    E -- NO --> F[nonce++]
    F --> D
    E -- YES --> G[6. Block is mined!<br/>Announces it to the entire network]
```

**Nonce** is a number that the miner changes to get a different hash. The SHA-256 hash function is one-way — you cannot predict what hash you will get, you have to try.

### Difficulty in Bitcoin

- The hash must start with a certain number of **leading zeros**
- The more zeros required, the harder it is (exponentially)
- Bitcoin adjusts difficulty every **2,016 blocks** (~2 weeks)
- If blocks were mined faster than 10 min → difficulty increases
- If they were mined slower → difficulty decreases
- In 2024, Bitcoin requires ~19+ leading zeros, meaning trillions of attempts

### Mining Reward

- The miner who finds a valid block receives a reward (block reward)
- Originally 50 BTC, halved approximately every ~4 years (halving)
- 2009: 50 BTC → 2012: 25 BTC → 2016: 12.5 BTC → 2020: 6.25 BTC → 2024: 3.125 BTC
- Additionally receives transaction fees from all transactions in the block

---

## Proof of Work

Proof of Work is a consensus mechanism that solves the problem: **How to agree on a single version of truth in a network where nobody trusts each other?**

### Principle

```mermaid
flowchart TD
    A["Input: index, timestamp,<br/>prev_hash, nonce, transactions"] --> B["SHA-256<br/>(one-way hash function)"]
    B --> C["Hash: 0000a7f3b2c1d8e9...<br/>Must start with N zeros"]
```

- The miner cannot cheat – the hash cannot be "chosen", it must be found by brute force
- Verification is instant — just compute the hash once and check the zeros
- **Asymmetry**: Finding a valid hash is hard, verifying it is easy

### Why SHA-256?

- Deterministic: same input = same output
- Avalanche effect: changing 1 bit of input changes ~50% of output bits
- One-way: the input cannot be determined from the hash
- Collision-resistant: it is practically impossible to find two different inputs with the same hash

---

## Implementation in MiniCoin

MiniCoin implements a simplified version of the Bitcoin protocol in C.

### Block Hash Computation

Function `block_compute_hash()` in `src/block.c`:

```
hash = SHA-256(index || timestamp || prev_hash || nonce || tx_hash1 || tx_hash2 || ...)
```

All block fields are concatenated into a single string and hashed using SHA-256 via the OpenSSL EVP interface. The result is a 64-character hexadecimal string.

### Block Mining

Function `block_mine()` in `src/block.c`:

```mermaid
flowchart TD
    A["nonce = 0"] --> B["hash = SHA-256(block)"]
    B --> C{"hash starts with '00'?<br/>(difficulty = 2)"}
    C -- NO --> D["nonce++"]
    D --> B
    C -- YES --> E["Block mined!<br/>Return attempt count"]
```

- **Difficulty**: Fixed value `MINING_DIFFICULTY = 2` (2 leading zeros)
- **Average attempts**: ~256 (16² = 256, because each hex digit has 16 possibilities)
- **Mining time**: Microseconds to milliseconds on modern hardware
- The application uses a visual animation simulating realistic mining time

### Block Validation

Function `block_validate()` in `src/block.c`:

1. Recomputes the hash from the block data (without the stored hash)
2. Verifies that the recomputed hash = stored hash
3. Verifies that the hash starts with the required number of zeros

---

## Block Structure

```mermaid
classDiagram
    class Block {
        uint32 index
        time_t timestamp
        char[65] prev_hash
        uint64 nonce
        char[65] hash
        int tx_count
        tx_t[10] transactions
    }
```

### Genesis Block (Block 0)

- Index: 0
- Timestamp: `1231006505` (January 3, 2009 – same as Bitcoin genesis)
- No transactions
- prev_hash: all zeros
- Mined with difficulty 2

### Block Linking

```mermaid
flowchart LR
    B0["Block 0<br/>hash: 00a..."] --> B1["Block 1<br/>prev: 00a...<br/>hash: 00b..."]
    B1 --> B2["Block 2<br/>prev: 00b...<br/>hash: 00c..."]
    B2 --> B3["Block 3<br/>prev: 00c...<br/>hash: 00d..."]
```

Each block contains the hash of the previous block. If someone changes a transaction in an old block, its hash changes, which breaks the link with all subsequent blocks – the entire chain becomes invalid.

---

## Transactions

### Transaction Structure

```mermaid
classDiagram
    class Transaction {
        char[65] sender
        char[65] receiver
        uint64 amount
        uint64 fee
        char[129] signature
        char[65] tx_hash
    }
```

### Transaction Hash

```
tx_hash = SHA-256(sender || receiver || amount || fee)
```

The signature is not part of the hash – the tx_hash itself is signed.

### Coinbase Transaction

A special transaction that creates new coins:
- Sender: `"COINBASE"` (special string)
- Receiver: miner's address
- Amount: `MINING_REWARD (50)` + sum of fees from all transactions in the block
- Does not require signature verification

### Mempool

- Array of up to 100 pending transactions
- Protected by a mutex (thread-safe)
- During mining: coinbase transaction is added first, then up to 9 more from the mempool
- Transactions with insufficient balance are skipped

---

## Blockchain Validation

Function `chain_validate()` in `src/chain.c`:

```mermaid
flowchart TD
    A["Start from block 1"] --> B["Check: block.prev_hash == previous.hash"]
    B --> C["Recompute block hash"]
    C --> D{"Hash matches and<br/>starts with '00'?"}
    D -- YES --> E{"Last block?"}
    E -- NO --> F["Move to next block"]
    F --> B
    E -- YES --> G["Chain is valid ✓"]
    D -- NO --> H["Chain is INVALID ✗"]
```

### Balance Computation

Function `chain_get_balance()`:
- Iterates through all blocks and transactions
- If the address is the receiver: +amount
- If the address is the sender: -(amount + fee)
- Simplified model (not the full UTXO model like Bitcoin)

---

## Consensus – Longest Chain Wins

If two miners find a block at approximately the same time, a **fork** occurs:

```mermaid
gitGraph
    commit id: "Block 0"
    commit id: "Block 1"
    branch miner-B
    commit id: "Block 2b (miner B)"
    checkout main
    commit id: "Block 2a (miner A)"
    commit id: "Block 3 (A continues)"
```

### Resolution in MiniCoin

Function `chain_replace()` in `src/chain.c`:

1. Receives a blockchain from another node
2. If it is **longer** than the local one AND also **valid** → replaces the local one
3. If it is the same length or shorter → ignores it

This way the entire network gradually agrees on a single version of the blockchain.

---

## Wallet and Digital Signatures

### Cryptography

- **Algorithm**: Ed25519 (elliptic curve, via OpenSSL)
- **Public key**: 32 bytes → 64-character hex string (= address)
- **Private key**: Stored in a PEM file (`wallet.pem`)

### Transaction Signing Process

```mermaid
flowchart LR
    A["Create TX<br/>(sender, receiver,<br/>amount, fee)"] --> B["tx_hash =<br/>SHA-256(data)"]
    B --> C["Ed25519 signature<br/>(private key + tx_hash)"]
    C --> D["Signed TX<br/>(128-char hex signature)"]
```

### Signature Verification

```mermaid
flowchart LR
    A["Decode address<br/>→ 32B public key"] --> B["Reconstruct<br/>EVP_PKEY"]
    B --> C["Ed25519 Verify<br/>(pubkey, tx_hash, signature)"]
    C --> D{"Valid?"}
    D -- YES --> E["TX is authentic ✓"]
    D -- NO --> F["TX is forged ✗"]
```

---

## P2P Network

### Architecture

```mermaid
graph TD
    N1["Node A<br/>:9333"] <--> N2["Node B<br/>:9334"]
    N1 <--> N3["Node C<br/>:9335"]
    N2 <--> N3
    N2 <--> N4["Node D<br/>:9336"]
    N3 <--> N4
```

- TCP server on a configurable port (default: 9333)
- Maximum 16 simultaneous connections (peers)
- Each peer runs in its own thread
- Communication: JSON over TCP, separated by newline

### Message Types

| Type | Description |
|------|-------------|
| `MSG_NEW_BLOCK` | Announcement of a new mined block |
| `MSG_NEW_TX` | Announcement of a new transaction |
| `MSG_REQUEST_CHAIN` | Request for the entire blockchain |
| `MSG_CHAIN_RESPONSE` | Response with the entire blockchain |
| `MSG_PEER_LIST` | Sharing the list of known nodes |
| `MSG_PING` / `MSG_PONG` | Availability check |

### Synchronization

```mermaid
sequenceDiagram
    participant A as New node
    participant B as Existing node
    A->>B: TCP connect
    A->>B: MSG_REQUEST_CHAIN
    B->>A: MSG_CHAIN_RESPONSE (entire blockchain)
    A->>A: Validation + potential replacement of local chain
    B->>A: MSG_NEW_TX (pending transactions from mempool)
```

### Serialization (protocol.c)

- Custom JSON implementation (no external library)
- Manual parsing using string functions (`strstr`, `strchr`)
- Support for nested structures (arrays of blocks containing arrays of transactions)

---

## MiniCoin vs Bitcoin Comparison

| Feature | MiniCoin | Bitcoin |
|---------|----------|---------|
| Hash function | SHA-256 | SHA-256 (double) |
| Difficulty | Fixed (2 zeros) | Dynamic (~19+ zeros) |
| Difficulty adjustment | None | Every 2,016 blocks |
| Target block time | N/A | ~10 minutes |
| Block reward | 50 coins (fixed) | 3.125 BTC (halving) |
| Max transactions/block | 10 | ~2,000-4,000 |
| Balance model | Cumulative sum | UTXO |
| Signatures | Ed25519 | ECDSA (secp256k1) |
| Address | Raw public key | Public key hash + Base58 |
| Network | TCP, max 16 peers | TCP, thousands of nodes |
| Scripting | None | Bitcoin Script |
| Merkle tree | No | Yes |
| Halving | No | Yes (~4 years) |
| SegWit / Lightning | No | Yes |

### What MiniCoin Simplifies

1. **No difficulty adjustment** – in real Bitcoin it is dynamic
2. **No Merkle tree** – Bitcoin hashes transactions into a tree, MiniCoin simply concatenates them
3. **Simplified balance model** – instead of UTXO model, uses cumulative sum
4. **Fixed reward** – no halving
5. **Simple serialization** – custom JSON instead of binary format
6. **Small network** – max 16 nodes, no discovery mechanism

MiniCoin serves as an **educational implementation** – it demonstrates the fundamental principles of blockchain and cryptocurrency in understandable code.
