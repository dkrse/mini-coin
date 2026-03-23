# MiniCoin – Deep Dive

Extended documentation covering advanced blockchain concepts, security mechanisms, and comparisons with Bitcoin.

## Contents

1. [Merkle Tree](#merkle-tree)
2. [UTXO Model vs. Cumulative Sum](#utxo-model-vs-cumulative-sum)
3. [Double-Spending Attack](#double-spending-attack)
4. [Halving and Economics](#halving-and-economics)
5. [Transaction Journey from Creation to Confirmation](#transaction-journey-from-creation-to-confirmation)
6. [Ed25519 vs ECDSA (secp256k1)](#ed25519-vs-ecdsa-secp256k1)
7. [Bitcoin Protocol Timeline](#bitcoin-protocol-timeline)
8. [Practical Examples](#practical-examples)

---

## Merkle Tree

### What is a Merkle Tree?

A Merkle tree (hash tree) is a data structure in which transactions are hashed in pairs until a single root hash remains – the **Merkle root**. This root is stored in the block header.

```mermaid
graph TD
    ROOT["Merkle Root<br/>Hash(AB + CD)"] --> HAB["Hash(A + B)"]
    ROOT --> HCD["Hash(C + D)"]
    HAB --> TXA["TX A"]
    HAB --> TXB["TX B"]
    HCD --> TXC["TX C"]
    HCD --> TXD["TX D"]
```

### Why is it Useful?

**1. Efficient Verification (SPV – Simplified Payment Verification)**

A light client (e.g., a mobile wallet) doesn't need to download the entire blockchain. It only needs block headers and a so-called **Merkle proof** – the path from the transaction to the root:

```mermaid
graph TD
    ROOT["Merkle Root ✓<br/>(from block header)"] --> HAB["Hash(A + B)<br/>(I compute)"]
    ROOT --> HCD["Hash(C + D)<br/>◀ I need this"]
    HAB --> TXA["Hash(A)<br/>◀ I need this"]
    HAB --> TXB["TX B<br/>◀ verifying"]

    style TXB fill:#4CAF50,color:#fff
    style TXA fill:#FFC107,color:#000
    style HCD fill:#FFC107,color:#000
    style ROOT fill:#2196F3,color:#fff
```

To verify TX B, I only need 2 hashes: Hash(A) and Hash(CD). Not all 4 transactions!

With 1,000 transactions in a block, I only need ~10 hashes instead of 1,000. With 1,000,000 transactions, only ~20 hashes. Logarithmic complexity.

**2. Manipulation Detection**

If someone changes even 1 bit in any transaction, the entire Merkle root changes → the block header changes → the block hash changes → the chain breaks.

### How Does MiniCoin Handle This?

MiniCoin **does not use a Merkle tree**. Instead, it simply concatenates all transaction hashes:

```
MiniCoin:  hash = SHA-256(index || timestamp || prev_hash || nonce || tx_hash1 || tx_hash2 || ...)

Bitcoin:   header_hash = SHA-256(SHA-256(version || prev_hash || merkle_root || timestamp || bits || nonce))
```

**Consequences of simplification:**
- SPV verification is not possible – the client must have the entire block
- Still secure for a small network – manipulation is detected during full validation
- Simpler implementation

---

## UTXO Model vs. Cumulative Sum

### Bitcoin: UTXO (Unspent Transaction Output)

In Bitcoin, there is no "account balance". Instead, there are **unspent transaction outputs** (UTXOs) that function like digital "coins":

```mermaid
flowchart LR
    subgraph "Bob has 3 UTXOs"
        U1["2.0 BTC<br/>(TX #47)"]
        U2["3.5 BTC<br/>(TX #89)"]
        U3["0.5 BTC<br/>(TX #12)"]
    end

    U1 --> TX["TX #150"]
    U2 --> TX

    TX --> O1["4.0 BTC → Rebeca"]
    TX --> O2["1.5 BTC → Bob<br/>(change)"]
    TX -.-> FEE["0.5 BTC<br/>fee → miner"]

    style U3 fill:#FFC107,color:#000
    style O1 fill:#4CAF50,color:#fff
    style O2 fill:#2196F3,color:#fff
```

After the transaction:
- Bob has: UTXO 0.5 BTC (TX #12) + UTXO 1.5 BTC (TX #150) = 2.0 BTC
- Rebeca has: UTXO 4.0 BTC (TX #150)

**UTXO advantages:**
- Parallel validation – independent UTXOs can be verified simultaneously
- Better privacy – each transaction can use different addresses
- Atomicity – a UTXO is either fully spent or not at all
- Simpler double-spending detection

### MiniCoin: Cumulative Sum

MiniCoin uses a simpler approach – iterates through the entire blockchain and sums up:

```mermaid
flowchart TD
    A["For each TX in blockchain"] --> B{"Am I the receiver?"}
    B -- YES --> C["balance += amount"]
    B -- NO --> D{"Am I the sender?"}
    D -- YES --> E["balance -= (amount + fee)"]
    D -- NO --> F["skip"]
    C --> G["Next TX"]
    E --> G
    F --> G
```

**Advantages of simplification:**
- Easy to understand
- Less code
- Sufficient for educational purposes

**Disadvantages:**
- Balance computation requires iterating through the entire blockchain
- No parallel processing possible
- No support for multiple addresses per wallet

---

## Double-Spending Attack

Double-spending is a fundamental problem of digital currencies – how to prevent someone from spending the same coins twice?

### Attack Scenario

```mermaid
flowchart TD
    A["Attacker has 10 coins"] --> B["TX 1: 10 coins → Store<br/>(for goods)"]
    A --> C["TX 2: 10 coins → Self<br/>(different address)"]
    B --> D["Store delivers goods"]
    C --> E["Attacker keeps coins"]
    D --> F["Goal: get goods<br/>AND keep coins"]
    E --> F
```

### How Proof of Work Prevents This

```mermaid
gitGraph
    commit id: "Block 100"
    commit id: "Block 101 (TX → Store)"
    branch attacker
    commit id: "Block 101' (TX → Self)"
    commit id: "Block 102' (must mine)"
    commit id: "Block 103' (must mine)"
    checkout main
    commit id: "Block 102"
    commit id: "Block 103"
    commit id: "Block 104 (network continues)"
```

**Why it doesn't work:**

1. The attacker must mine an alternative chain **faster** than the entire network mines the honest chain
2. This requires **> 50% of computational power** of the entire network (so-called 51% attack)
3. The more blocks added after the transaction, the exponentially harder the attack becomes
4. This is why it's recommended to wait for **6 confirmations** (6 blocks after the transaction)

### Attacker Success Probability

| Attacker's share of power | Probability after 1 block | After 6 blocks |
|---------------------------|---------------------------|-----------------|
| 10% | 20.5% | 0.1% |
| 25% | 41.0% | 4.7% |
| 30% | 46.0% | 10.0% |
| 45% | 49.9% | 46.0% |
| 51% | 100% (eventually) | 100% (eventually) |

### How MiniCoin Handles This

MiniCoin uses the same principle – **longest valid chain wins** (`chain_replace()` in `src/chain.c`). If an attacker creates a longer chain, the network accepts it. In a small network with low difficulty, a 51% attack is trivial – that's why MiniCoin is suitable only for education, not for real use.

---

## Halving and Economics

### Bitcoin: Controlled Emission

Bitcoin has a fixed maximum number of coins: **21,000,000 BTC**. The block reward halves every 210,000 blocks (~4 years):

```mermaid
xychart-beta
    title "Block Reward (BTC)"
    x-axis ["2009", "2012", "2016", "2020", "2024", "2028"]
    y-axis "BTC" 0 --> 55
    bar [50, 25, 12.5, 6.25, 3.125, 1.5625]
```

**Key dates:**

| Event | Year | Reward | Total mined |
|-------|------|--------|-------------|
| Genesis | 2009 | 50 BTC | 0 |
| 1st halving | 2012 | 25 BTC | 10,500,000 |
| 2nd halving | 2016 | 12.5 BTC | 15,750,000 |
| 3rd halving | 2020 | 6.25 BTC | 18,375,000 |
| 4th halving | 2024 | 3.125 BTC | 19,687,500 |
| Last coin | ~2140 | 0 BTC | 21,000,000 |

After ~2140, miners will be rewarded **exclusively from transaction fees**.

### MiniCoin: Unlimited Emission

- Reward: fixed 50 coins per block (forever)
- No halving
- No maximum number of coins
- Coins are created indefinitely
- In the real world, this would cause infinite inflation. For educational purposes, however, it is sufficient.

### Why is Halving Important?

1. **Deflation instead of inflation** – limited supply = value increases with growing demand
2. **Predictability** – everyone knows how many BTC will exist at any given time
3. **Miner incentive** – gradual transition from rewards to fees ensures long-term network security
4. **Digital gold** – just like gold, Bitcoin becomes harder to "mine" over time

---

## Transaction Journey from Creation to Confirmation

Complete lifecycle of a transaction in MiniCoin:

```mermaid
flowchart TD
    A["1. TRANSACTION CREATION<br/>tx_create(sender, receiver, amount, fee)<br/>tx_compute_hash() = SHA-256(sender||receiver||amount||fee)"] --> B["2. SIGNING<br/>wallet_sign_tx(wallet, &tx)<br/>Ed25519 signs tx_hash with private key<br/>→ 128-char hex signature"]
    B --> C["3. MEMPOOL<br/>Added to local mempool (max 100 TXs)<br/>Broadcast to all peers (MSG_NEW_TX)<br/>Status: pending"]
    C --> D["4. BLOCK MINING<br/>Coinbase TX (50 + fees) as TX[0]<br/>Add valid TXs from mempool (max 9)<br/>block_mine(): nonce++, until hash starts with '00'"]
    D --> E["5. VALIDATION AND ADDITION TO CHAIN<br/>chain_add_block():<br/>• block.index == last.index + 1<br/>• block.prev_hash == last.hash<br/>• hash starts with '00' and is correct"]
    E --> F["6. NETWORK PROPAGATION<br/>node_broadcast_block() → all peers<br/>Peers validate and add block<br/>Mempool is cleared"]
```

### Where Can a Transaction Fail?

| Step | Possible error | Result |
|------|---------------|--------|
| Signing | Invalid private key | TX is not signed |
| Mempool | Mempool full (100 TXs) | TX is dropped |
| Mining | Insufficient balance | TX is skipped |
| Validation | Invalid hash / prev_hash | Block is rejected |
| Propagation | Peer offline | Peer synchronizes later |

---

## Ed25519 vs ECDSA (secp256k1)

### MiniCoin: Ed25519

Ed25519 is a digital signature scheme built on the elliptic curve Curve25519 (designed by Daniel J. Bernstein, 2011).

| Parameter | Value |
|-----------|-------|
| Curve | Twisted Edwards curve (Curve25519) |
| Private key | 32 bytes (256 bits) |
| Public key | 32 bytes (256 bits) |
| Signature | 64 bytes (512 bits) |
| Security level | ~128 bits |

**Ed25519 advantages:**
- **Speed**: Both signing and verification are very fast
- **Constant time**: Operations run in constant time → resistant to timing attacks
- **Small keys and signatures**: 32B key, 64B signature
- **Deterministic signatures**: Same message + key = same signature (no random nonce)
- **Fault resistance**: Does not require a quality random number generator during signing

### Bitcoin: ECDSA (secp256k1)

Bitcoin uses ECDSA (Elliptic Curve Digital Signature Algorithm) over the secp256k1 curve.

| Parameter | Value |
|-----------|-------|
| Curve | secp256k1 (Koblitz curve) |
| Private key | 32 bytes (256 bits) |
| Public key | 33 bytes (compressed) / 65 bytes (uncompressed) |
| Signature | 70-72 bytes (DER encoding) |
| Security level | ~128 bits |

### Comparison

| Feature | Ed25519 (MiniCoin) | ECDSA secp256k1 (Bitcoin) |
|---------|-------------------|--------------------------|
| Signing speed | Very fast | Fast |
| Verification speed | Very fast | Slower |
| Signature size | 64 B (fixed) | 70-72 B (variable) |
| Public key size | 32 B | 33 B (compressed) |
| Deterministic | Yes (always) | Optionally (RFC 6979) |
| Susceptible to nonce errors | No | Yes (if bad RNG) |
| Batch verification | Yes (native) | No (standard) |
| Year of creation | 2011 | 2000 (curve 2009) |

### Why Doesn't Bitcoin Use Ed25519?

- When Satoshi Nakamoto designed Bitcoin in 2008-2009, Ed25519 did not yet exist
- secp256k1 was a less commonly used curve (most systems used P-256), which some consider an advantage – less chance of a backdoor from the NSA
- Migration to a different signature algorithm would require a hard fork
- Newer cryptocurrencies (Solana, Cardano, Stellar) already use Ed25519

### MiniCoin Address vs Bitcoin Address

```mermaid
flowchart TD
    subgraph "MiniCoin (direct public key)"
        M1["Public key (32B)"] --> M2["Hex encoding<br/>→ 64 characters"]
        M2 --> M3["a85f3e2c...d4b1"]
    end

    subgraph "Bitcoin (hash + encoding)"
        B1["Public key (33B)"] --> B2["SHA-256"]
        B2 --> B3["RIPEMD-160<br/>→ 20 bytes"]
        B3 --> B4["Version (1B) + hash (20B)"]
        B4 --> B5["Checksum: SHA-256(SHA-256(...))<br/>→ first 4 bytes"]
        B5 --> B6["Base58Check encoding"]
        B6 --> B7["1A1zP1eP5QGefi2DMP..."]
    end
```

Bitcoin adds RIPEMD-160 hash and Base58 encoding for shorter addresses and typo detection (checksum).

---

## Bitcoin Protocol Timeline

```mermaid
timeline
    title History of the Bitcoin Protocol
    2008 : Satoshi Nakamoto publishes the whitepaper
    2009 : Genesis block (January 3)
         : First transaction Satoshi → Hal Finney (10 BTC)
         : Reward 50 BTC per block
    2010 : First real purchase – 10,000 BTC for 2 pizzas (~$41)
         : First exchanges emerge (Mt. Gox)
    2011 : Bitcoin reaches parity with USD ($1 = 1 BTC)
         : Altcoins emerge (Litecoin, Namecoin)
    2012 : 1st HALVING – reward drops to 25 BTC
         : P2SH – more complex conditions (multisig)
    2013 : Bitcoin exceeds $1,000
    2015 : Lightning Network whitepaper
         : Scaling debates (block size debate)
    2016 : 2nd HALVING – reward drops to 12.5 BTC
    2017 : SegWit activated – fixes transaction malleability
         : Bitcoin Cash hard fork
         : Bitcoin reaches ~$20,000
    2018 : Lightning Network launched on mainnet
    2020 : 3rd HALVING – reward drops to 6.25 BTC
         : Institutional investors (MicroStrategy, Tesla)
    2021 : Taproot upgrade – Schnorr signatures
         : Bitcoin reaches ~$69,000
         : El Salvador adopts Bitcoin as legal tender
    2023 : Ordinals – NFTs directly on the Bitcoin blockchain
    2024 : 4th HALVING – reward drops to 3.125 BTC
         : Spot Bitcoin ETF approved in the USA
         : Bitcoin exceeds $100,000
    2028 : 5th HALVING (expected) – 1.5625 BTC
    2140 : Last satoshi mined – 21M BTC
```

### Key Technical Improvements

| Improvement | Year | What it solved |
|------------|------|----------------|
| **P2SH** | 2012 | More complex transaction conditions (multisig) |
| **SegWit** | 2017 | Transaction malleability, more efficient blocks |
| **Lightning** | 2018 | Scaling – millions of TXs per second off-chain |
| **Taproot** | 2021 | Schnorr signatures, better smart contract privacy |
| **Ordinals** | 2023 | NFTs and data directly on the Bitcoin blockchain |

---

## Practical Examples

### Example 1: Block Hash

Input for the hash function:

```
index:     1
timestamp: 1700000000
prev_hash: 00a1b2c3d4e5f6a7b8c9d0e1f2a3b4c5d6e7f8a9b0c1d2e3f4a5b6c7d8e9f0a1
nonce:     142
tx_hashes: abc123...def456...

Concatenated input:
"1|1700000000|00a1b2c3d4...f0a1|142|abc123...def456..."
```

SHA-256 output:

```
INVALID hash (nonce=141): "7f3a2b1c9d8e..."  ← doesn't start with "00"
INVALID hash (nonce=142): "e5d4c3b2a1f0..."  ← doesn't start with "00"
  VALID hash (nonce=143): "0045cd89ef12..."  ← starts with "00" ✓
```

### Example 2: Invalid vs Valid Block

```json
// VALID BLOCK:
{
  "index": 1,
  "timestamp": 1700000000,
  "prev_hash": "00a1b2c3...f0a1",
  "nonce": 143,
  "hash": "0045cd89...1234",
  "tx_count": 2,
  "transactions": [
    {
      "sender": "COINBASE",
      "receiver": "a85f3e2c...d4b1",
      "amount": 51,
      "fee": 0,
      "signature": "COINBASE",
      "tx_hash": "abc123..."
    },
    {
      "sender": "a85f3e2c...d4b1",
      "receiver": "b2d4f6a8...c3e5",
      "amount": 10,
      "fee": 1,
      "signature": "def456...789abc",
      "tx_hash": "xyz789..."
    }
  ]
}
```

```json
// INVALID BLOCK – 3 problems:
{
  "index": 1,
  "timestamp": 1700000000,
  "prev_hash": "ff00112233...",       // ✗ doesn't match block 0's hash
  "nonce": 5,
  "hash": "a8b7c6d5e4...",           // ✗ doesn't start with "00"
  "tx_count": 1,
  "transactions": [
    {
      "sender": "COINBASE",
      "receiver": "a85f3e2c...d4b1",
      "amount": 9999,                 // ✗ excessive reward
      "fee": 0
    }
  ]
}
```

### Example 3: JSON Message Between Nodes

A new block is propagated in the network as a JSON message:

```json
{"type": 0, "payload": {"index":1,"timestamp":1700000000,"prev_hash":"00a1b2...","nonce":143,"hash":"0045cd...","tx_count":1,"transactions":[{"sender":"COINBASE","receiver":"a85f3e...","amount":50,"fee":0,"signature":"COINBASE","tx_hash":"abc123..."}]}}
```

Breakdown:
- `type: 0` = `MSG_NEW_BLOCK`
- `type: 1` = `MSG_NEW_TX`
- `type: 2` = `MSG_REQUEST_CHAIN`
- `type: 3` = `MSG_CHAIN_RESPONSE`
- Message is terminated by `\n` (newline-delimited JSON)

### Example 4: Signature Verification

```mermaid
flowchart LR
    subgraph "1. Transaction"
        TX["sender: a85f3e2c...d4b1<br/>receiver: b2d4f6a8...c3e5<br/>amount: 10, fee: 1"]
    end

    subgraph "2. Hash"
        HASH["tx_hash = SHA-256(...)<br/>= 789abc123def..."]
    end

    subgraph "3. Signature"
        SIG["Ed25519_Sign(priv_key, tx_hash)<br/>= 4a5b6c7d8e9f...<br/>(128 hex = 64 bytes)"]
    end

    subgraph "4. Verification"
        VER["Ed25519_Verify(<br/>pub_key, tx_hash, signature)<br/>→ VALID ✓"]
    end

    TX --> HASH --> SIG --> VER
```
