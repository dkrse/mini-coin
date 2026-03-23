# Changelog

All changes in the MiniCoin project.

## [0.5.0] — 2026-03-23

### Added
- **docs/algorithms.md** — new documentation of algorithms and principles
  - How mining works in Bitcoin (why it is intentionally slow)
  - Proof of Work, principle, asymmetry, SHA-256
  - Mining implementation in MiniCoin (difficulty 2, ~256 attempts)
  - Block structure and block linking
  - Transactions, coinbase, mempool
  - Blockchain validation
  - Consensus — longest chain wins
  - Wallet and Ed25519 signatures
  - P2P network and synchronization
  - Comparison table MiniCoin vs Bitcoin
- **docs/deep-dive.md** — extended documentation of advanced concepts
  - Merkle tree and SPV verification
  - UTXO model vs. cumulative sum (with Bob → Rebeca example)
  - Double-spending attack – scenario, defense, probabilities
  - Halving and Bitcoin economics (emission curve, halving table)
  - Transaction journey from creation to confirmation (complete flowchart)
  - Ed25519 vs ECDSA (secp256k1), comparison, why Bitcoin doesn't use Ed25519
  - Bitcoin protocol timeline (2008–2140)
  - Practical examples (hashes, valid/invalid block, JSON messages, signature verification)

### Changed
- **docs/architecture.md** — ASCII diagrams replaced with Mermaid diagrams (layers, data flows, sequence diagrams)
- **README.md** — ASCII diagrams (Merkle tree, network topology) replaced with Mermaid, added links to algorithms.md and deep-dive.md, updated project structure
- All docs use custom names (Bob, Rebeca, Arcana) instead of Slovak names

## [0.4.0] — 2026-03-22

### Added
- **Mempool synchronization on peer connection**
  - New peer automatically receives all pending TXs from mempool
  - Callback `on_peer_connected` — node sends TXs to new peer
  - Function `node_send_tx()` for sending TX to a specific peer
  - Without this, a new node didn't know about pending transactions and couldn't confirm them by mining
- **CLI animations**
  - Spinner animation during key generation, genesis block, connecting
  - Mining animation showing changing hashes and nonce in real time
  - Animation during transaction sending (signing, broadcast)
  - Animation during peer connection and synchronization

### Changed
- Documentation updated, added VPN/Tailscale scenarios, Merkle tree and Script explanations
- Removed references to SSH tunneling (not needed)

## [0.3.0] — 2026-03-22

### Added
- **Transaction fees**
  - Every transaction requires a minimum fee of 1 coin
  - Miner receives reward of 50 coins + fees from all transactions in the block
  - Sender is charged amount + fee
  - Transaction display shows the fee

### Changed
- `tx_t` structure extended with `fee` field
- `tx_create()` accepts `fee` parameter
- `tx_compute_hash()` includes fee in hash computation
- `chain_get_balance()` deducts fee from sender's balance
- Coinbase transaction contains reward + sum of fees from the block
- Protocol serializes/deserializes the `fee` field

## [0.2.0] — 2026-03-22

### Fixed
- **Segmentation fault on peer connection**
  - `blockchain_t` is allocated on the heap instead of the stack (struct is too large)
  - `protocol_parse_msg()` correctly parses nested JSON payload (bracket counting)
- **Chain synchronization on connection**
  - Both nodes request each other's chain (not just the connecting node)
  - New block is not forwarded back to the sender (loop prevention)
- **Duplicate blocks are silently ignored** (without error messages)

### Changed
- `broadcast_block_except()` new internal function — block is not sent back to the peer it came from
- Error messages for incorrect block index removed (common situation during synchronization)

## [0.1.0] — 2026-03-22

### Added
- **Blockchain**
  - Genesis block with fixed timestamp (Bitcoin genesis: 2009-01-03)
  - SHA-256 hashing via OpenSSL
  - Mining with difficulty 2 (hash must start with "00")
  - Full chain validation
  - Longest chain wins consensus
- **Transactions**
  - Regular transactions (sender → receiver)
  - Coinbase transactions (mining reward: 50 coins)
  - UTXO balance validation
- **Wallet**
  - Ed25519 key pair via OpenSSL
  - Address = hex-encoded public key (64 characters)
  - Transaction signing and verification
  - Save/load from PEM file
- **Network**
  - TCP server on configurable port (default: 9333)
  - Connection to peers via host:port
  - Automatic chain synchronization on connection
  - Broadcast of new blocks and transactions
- **Protocol**
  - JSON message format terminated by newline
  - Message types: NEW_BLOCK, NEW_TX, REQUEST_CHAIN, CHAIN_RESPONSE, PING, PONG
  - Serialization/deserialization of blocks, transactions, and entire blockchain
- **CLI**
  - Interactive menu with Unicode borders
  - Block mining
  - Sending transactions
  - Display of blockchain, wallet, mempool, network status
  - Clean shutdown via SIGINT (Ctrl+C)
- **Mempool**
  - Array of pending transactions (max 100)
  - Thread-safe access via mutex
