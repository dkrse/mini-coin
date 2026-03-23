# MiniCoin — Decentralized Currency

A simplified cryptocurrency implementation inspired by Bitcoin, written in C.
Designed to demonstrate the principles of blockchain, proof-of-work, digital signatures,
and peer-to-peer networking.

Nodes connect via TCP and form a decentralized network
where blocks and transactions are automatically propagated between all participants.
Works on LAN and via VPN (e.g., Tailscale, WireGuard).

## Features

- **Blockchain** — chain of blocks linked by SHA-256 hashes
- **Proof of Work** — block mining (difficulty 2, fast for demo purposes)
- **Ed25519 wallet** — key generation, transaction signing
- **Transactions with fees** — sending coins with a transaction fee for the miner
- **P2P network** — TCP communication, broadcast of blocks and transactions
- **Mempool synchronization** — new peer automatically receives pending transactions
- **Consensus** — longest valid chain wins
- **Animated mining** — visual display of the nonce search process

## Dependencies

- **GCC** (or another C11 compiler)
- **OpenSSL** (libssl-dev / openssl-devel)
- **pthreads** (standard part of glibc)

### Installing Dependencies

```bash
# Fedora / RHEL
sudo dnf install openssl-devel gcc make

# Ubuntu / Debian
sudo apt install libssl-dev gcc make

# Arch
sudo pacman -S openssl gcc make
```

## Compilation

```bash
make
```

## Running

After compilation, the binary is located in `build/bin/`:

```bash
# Start a node on the default port 9333
./build/bin/minicoin

# Start a node on a custom port
./build/bin/minicoin 9334

# Or via make:
make run      # port 9333
make run2     # port 9334
```

## Usage

After starting, an interactive menu is displayed:

```
╔═════════════════════════════════════════════════════════════════════════════╗
║  MiniCoin Node [localhost:9333]                                             ║
║  Chain: 1 blocks | Peers: 0 | Balance: 0 coin                              ║
║  Address: a85fe50b275b1106bb0fc983dc9162abd99d0f639078efd41a6877bc5254dcbf  ║
╠═════════════════════════════════════════════════════════════════════════════╣
║  [1] Mine block                                                             ║
║  [2] Send transaction                                                       ║
║  [3] Show blockchain                                                        ║
║  [4] Show wallet                                                            ║
║  [5] Connect peer                                                           ║
║  [6] Network status                                                         ║
║  [7] Mempool                                                                ║
║  [q] Quit                                                                   ║
╚═════════════════════════════════════════════════════════════════════════════╝
```

### Basic Workflow

1. **Connect peer** `[5]` — first connect to other nodes
2. **Mine block** `[1]` — earn 50 coins (mining reward)
3. **Send transaction** `[2]` — enter the receiver's address, amount, and fee
4. **Mine block** `[1]` — the transaction is confirmed and included in a block

### Connecting Nodes

#### On a Single Machine (Two Terminals)

```bash
# Terminal 1
./minicoin 9333

# Terminal 2
./minicoin 9334
# In menu: [5] → localhost → 9333
```

#### On Two Machines in LAN

```bash
# PC-A (192.168.1.100)
./minicoin 9333

# PC-B (192.168.1.110)
./minicoin 9333
# In menu: [5] → 192.168.1.100 → 9333
```

#### Via VPN (Tailscale, WireGuard)

```bash
# PC-A (Tailscale IP: 100.64.0.1)
./minicoin 9333

# PC-C (remote, Tailscale IP: 100.64.0.2)
./minicoin 9333
# In menu: [5] → 100.64.0.1 → 9333
```

Connecting via VPN works the same as on LAN — enter the peer's VPN IP address.
No tunnel or special configuration is needed.

### Scenario with 3 Nodes (LAN + VPN)

```mermaid
graph LR
    A["PC-A\n192.168.1.100"] <-->|LAN| B["PC-B\n192.168.1.110"]
    A <-->|Tailscale| C["PC-C\n100.64.0.2"]
```

1. **A** starts minicoin, connects to **C** (via Tailscale IP)
2. **A** mines a block → 50 coins, block is broadcast to **C**
3. **A** sends 5 coins to **C** (fee: 2) → TX in mempool of A and C
4. **B** connects to **C** → receives blockchain + **pending TXs from mempool**
5. **B** mines a block → includes TX → gets 50 reward + 2 fee = **52 coins**
6. **A**: 50 - 5 - 2 = **43 coins**, **C**: **5 coins**, **B**: **52 coins**

### Transaction Example

```
PC-A: Mines 2 blocks → balance 100 coins
PC-A: Sends 10 coins to PC-B's address with a fee of 1 coin
PC-A: Mines a block → transaction confirmed
PC-A: Balance = 100 - 10 - 1 + 50 = 139 coins (also received the mining reward)
PC-B: Balance = 10 coins
```

If PC-B mined the block instead:

```
PC-A: Balance = 100 - 10 - 1 = 89 coins
PC-B: Balance = 10 + 50 + 1 = 61 coins (received coins + reward + fee)
```

## Important Principles

### Transactions Do Not Confirm Themselves

A sent transaction is only in the **mempool** (waiting area). Until someone mines a block,
the transaction is not confirmed and balances do not change. This is why fees are important —
they incentivize miners to confirm transactions.

### Mempool Is Synchronized

When a new node connects, it receives not only the blockchain but also **all pending
transactions from the peer's mempool**. Thanks to this, any node can mine a block
and include pending transactions.

### Local Mining Before Connecting to the Network

Technically, you can mine without being connected to the network — mining is a purely local
operation (searching for a nonce). The problem arises when you connect:

1. **Your chain is shorter than the network's** (most common case) — the network mines
   with multiple nodes simultaneously, so it is almost always faster. After connecting,
   your local chain **is replaced by the longer chain from the network**. All your
   locally mined blocks, coins, and transactions **disappear**.

2. **Your chain is longer** (very unlikely) — the network would adopt
   your chain. In practice, this doesn't happen because one computer cannot outperform
   the computational power of the entire network.

**Therefore: always connect to the network first, then mine.** Otherwise you mine for nothing.

In real Bitcoin, the same principle applies — that's why mining pools exist,
where miners combine their power. Solo mining on a single computer is practically
meaningless today.

### Longest Chain Wins

If two nodes mine a block simultaneously, a fork occurs. The **longest valid chain** wins.
The shorter one is discarded, and its transactions return to the mempool (in real Bitcoin;
in this demo version they are lost).

## What MiniCoin Lacks (That Real Bitcoin Has)

### Merkle Tree

In Bitcoin, transactions in a block are hashed into a tree structure:

```mermaid
graph TD
    ROOT["Root Hash"] --> HAB["Hash AB"]
    ROOT --> HCD["Hash CD"]
    HAB --> HA["Hash A"]
    HAB --> HB["Hash B"]
    HCD --> HC["Hash C"]
    HCD --> HD["Hash D"]
    HA --> TXA["TX A"]
    HB --> TXB["TX B"]
    HC --> TXC["TX C"]
    HD --> TXD["TX D"]
```

Advantage: to verify a single transaction you don't need to download the entire block —
a few hashes suffice (Merkle proof). Important for mobile wallets (SPV clients).

MiniCoin simply concatenates all TX hashes.

### Bitcoin Script

In Bitcoin, a transaction contains a small program that defines spending conditions:

- **Multisig** — spending requires 2 of 3 signatures (e.g., a company account)
- **Timelock** — funds can only be spent after a certain time
- **Hash lock** — the basis for the Lightning Network

MiniCoin only has simple "sender → receiver" with a single Ed25519 signature.

### Other Differences

| Feature | MiniCoin | Bitcoin |
|---------|----------|---------|
| Difficulty | Fixed 2 zeros | Dynamic, ~19+ zeros |
| Block reward | Always 50 | Halving every ~4 years |
| Cryptography | Ed25519 | ECDSA secp256k1 |
| Address | Raw public key | Base58Check / Bech32 |
| Script | No | Bitcoin Script |
| Merkle tree | No | Yes |
| UTXO | Simplified | Full UTXO set |
| Peer discovery | Manual | DNS seeds, addr messages |
| Block time | Instant | ~10 minutes |
| Mempool | Simple array | Priority queue by fee |

## Project Structure

```
├── Makefile                 # Build system
├── README.md                # This file
├── LICENSE                  # MIT License
├── build/                   # Build output (generated)
│   ├── bin/
│   │   └── minicoin         # Executable application
│   └── obj/                 # Object files (.o)
├── include/                 # Header files
│   ├── block.h              # Block, hashing, mining
│   ├── chain.h              # Blockchain, validation, consensus
│   ├── net.h                # TCP network, peer management
│   ├── protocol.h           # JSON message serialization
│   ├── tx.h                 # Transactions, UTXO, fees
│   └── wallet.h             # Ed25519 keys, signing
├── src/                     # Source files
│   ├── block.c
│   ├── chain.c
│   ├── main.c               # CLI menu, main loop, animations
│   ├── net.c
│   ├── protocol.c
│   ├── tx.c
│   └── wallet.c
└── docs/                    # Documentation
    ├── architecture.md      # System architecture
    ├── algorithms.md        # Algorithms and principles (PoW, SHA-256, mining)
    ├── deep-dive.md         # Deep dive (Merkle, UTXO, double-spending, halving)
    ├── changelog.md         # Change history
    └── diagrams.md          # Mermaid diagrams
```

## Documentation

- [Architecture](docs/architecture.md) — detailed description of layers and modules
- [Algorithms and Principles](docs/algorithms.md) — PoW, SHA-256, mining, consensus, signatures
- [Deep Dive](docs/deep-dive.md) — Merkle tree, UTXO, double-spending, halving, Ed25519 vs ECDSA
- [Diagrams](docs/diagrams.md) — Mermaid diagrams of processes and data flows
- [Changelog](docs/changelog.md) — change history

## Author
krse

## License

MIT License — see [LICENSE](LICENSE).
