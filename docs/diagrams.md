# MiniCoin — Diagrams

## 1. Transaction Lifecycle

```mermaid
sequenceDiagram
    participant A as Node A (sender)
    participant MA as Mempool A
    participant B as Node B (receiver)
    participant MB as Mempool B
    participant T as Miner (any node)

    A->>A: Creates TX (sender, receiver, amount, fee)
    A->>A: Signs TX with private key (Ed25519)
    A->>MA: Adds TX to local mempool
    A->>B: Broadcasts TX via TCP

    B->>MB: Adds TX to mempool

    Note over MA,MB: TX waits in mempool for confirmation...<br/>Without mining, the transaction is NOT confirmed.

    T->>T: Starts mining a new block
    T->>T: Takes TXs from mempool
    T->>T: Verifies sender balance (amount + fee ≤ balance)
    T->>T: Creates coinbase TX (50 reward + fees)
    T->>T: Mining: searches for nonce where SHA-256 starts with "00"
    T->>T: Nonce found → block mined

    T->>A: Broadcasts new block
    T->>B: Broadcasts new block

    A->>A: Validates block, adds to chain
    B->>B: Validates block, adds to chain

    Note over A,B: TX is confirmed. Balances updated.
```

## 2. Peer Connection — Chain + Mempool Synchronization

```mermaid
sequenceDiagram
    participant A as Node A (existing)
    participant B as Node B (new)

    Note over A: Has blockchain + TXs in mempool

    B->>A: TCP connect
    A->>B: REQUEST_CHAIN
    B->>A: REQUEST_CHAIN
    A->>B: CHAIN_RESPONSE (entire blockchain)
    B->>A: CHAIN_RESPONSE (entire blockchain)

    Note over A,B: Both compare chains → longer one wins

    A->>B: NEW_TX (TX #1 from mempool)
    A->>B: NEW_TX (TX #2 from mempool)
    A->>B: NEW_TX (TX #N from mempool)

    Note over B: Now has blockchain AND pending TXs.<br/>Can mine and confirm transactions.
```

## 3. Scenario with 3 Nodes (LAN + VPN)

```mermaid
sequenceDiagram
    participant A as Node A (LAN)
    participant C as Node C (VPN/Tailscale)
    participant B as Node B (LAN)

    Note over A,C: Phase 1: Connection A→C

    A->>C: TCP connect (via Tailscale IP)
    A-->C: Chain sync (both have only genesis)

    Note over A: Phase 2: Mining

    A->>A: Mines block #1 → 50 coins
    A->>C: NEW_BLOCK (#1)

    Note over A: Phase 3: Transaction A→C

    A->>A: Creates TX: 5 coins + 2 fee
    A->>C: NEW_TX
    C->>C: Adds to mempool

    Note over B: Phase 4: B connects

    B->>C: TCP connect
    C->>B: CHAIN_RESPONSE (2 blocks)
    C->>B: NEW_TX (pending TX from mempool)

    Note over B: Phase 5: B mines

    B->>B: Mines block #2 (coinbase 50 + fee 2 = 52)
    B->>C: NEW_BLOCK (#2)
    C->>A: NEW_BLOCK (#2)

    Note over A,B: Result: A=43, C=5, B=52
```

## 4. Block Structure

```mermaid
graph TD
    subgraph "Block #N"
        I[index: N]
        TS[timestamp]
        PH[prev_hash: hash of block N-1]
        NC[nonce: number found by mining]
        H[hash: SHA-256 of entire block]

        subgraph "Transactions"
            TX0["TX 0: COINBASE → miner: 50 + fees"]
            TX1["TX 1: Bob → Arcana: 10 coins (fee: 1)"]
            TX2["TX 2: Arcana → Rebeca: 5 coins (fee: 1)"]
        end
    end

    PH -.->|"points to"| PREV[Block #N-1 hash]

    style TX0 fill:#2d5,stroke:#333
    style H fill:#25d,stroke:#333
    style PH fill:#d52,stroke:#333
```

## 5. Blockchain — Chain of Blocks

```mermaid
graph LR
    subgraph G["Genesis Block #0"]
        G_PH["prev: 000...000"]
        G_H["hash: 00005f2f..."]
        G_N["nonce: 873"]
    end

    subgraph B1["Block #1"]
        B1_PH["prev: 00005f2f..."]
        B1_H["hash: 00182d93..."]
        B1_TX["COINBASE → Miner: 50"]
    end

    subgraph B2["Block #2"]
        B2_PH["prev: 00182d93..."]
        B2_H["hash: 0007c2c0..."]
        B2_TX["COINBASE → Miner: 52<br/>Bob → Arcana: 5 (fee: 2)"]
    end

    G -->|"hash → prev_hash"| B1
    B1 -->|"hash → prev_hash"| B2
    B2 -->|"..."| B3["Block #3"]
```

## 6. Mining (Proof of Work)

```mermaid
flowchart TD
    A[Start mining] --> B[Set nonce = 0]
    B --> C["Build string: index + timestamp + prev_hash + nonce + TX hashes"]
    C --> D["Compute SHA-256(string)"]
    D --> E{"Hash starts with '00'?"}
    E -->|No| F[nonce++]
    F --> C
    E -->|Yes| G["Block mined!"]
    G --> H[Add to chain]
    H --> I[Broadcast to peers]

    style G fill:#2d5,stroke:#333
    style E fill:#d92,stroke:#333
```

## 7. Consensus — Longest Chain Wins

```mermaid
flowchart TD
    A["Received new chain from peer"] --> B{"Is it longer than local?"}
    B -->|No| C["Ignore — our chain is longer/equal"]
    B -->|Yes| D{"Is it valid?<br/>(validate all blocks)"}
    D -->|No| E["Reject — invalid chain"]
    D -->|Yes| F["Replace local chain"]

    F --> G["Offline blocks are lost!"]

    style C fill:#d52,stroke:#333
    style E fill:#d52,stroke:#333
    style F fill:#2d5,stroke:#333
    style G fill:#d92,stroke:#333
```

## 8. Offline Mining — Why It Doesn't Work

```mermaid
sequenceDiagram
    participant O as Offline node
    participant S as Network (other nodes)

    Note over O: Mines 3 blocks offline

    O->>O: Block #1 (offline)
    O->>O: Block #2 (offline)
    O->>O: Block #3 (offline)

    Note over S: Network meanwhile mined 10 blocks

    O->>S: Connects to network
    S->>O: CHAIN_RESPONSE (10 blocks)

    Note over O: Network has longer chain (10 > 3)<br/>→ local chain is REPLACED<br/>→ offline blocks and coins DISAPPEAR

    O->>O: Chain replaced, balance = 0
```

## 8b. Local Mining vs. Network — Chain Comparison

```mermaid
graph TD
    subgraph "Offline node — mined 3 blocks"
        OG["Genesis #0"] --> O1["Block #1<br/>COINBASE → Me: 50"]
        O1 --> O2["Block #2<br/>COINBASE → Me: 50"]
        O2 --> O3["Block #3<br/>COINBASE → Me: 50"]
        BAL_O["My balance: 150 coins"]
    end

    subgraph "Network — mined 7 blocks"
        SG["Genesis #0"] --> S1["Block #1"]
        S1 --> S2["Block #2"]
        S2 --> S3["Block #3"]
        S3 --> S4["Block #4"]
        S4 --> S5["Block #5"]
        S5 --> S6["Block #6"]
        S6 --> S7["Block #7"]
    end

    subgraph "After connecting"
        R["Network has 7 blocks > my 3 blocks"]
        R --> D["My chain is REPLACED by network's"]
        D --> L["My offline blocks DISAPPEARED"]
        L --> Z["My balance: 0 coins"]
    end

    style O1 fill:#d52,stroke:#333
    style O2 fill:#d52,stroke:#333
    style O3 fill:#d52,stroke:#333
    style BAL_O fill:#d52,stroke:#333
    style Z fill:#d52,stroke:#333
    style S7 fill:#2d5,stroke:#333
```

**Why does this happen?** The "longest chain wins" consensus rule exists so that
the network always agrees on a single version of truth. One computer has no chance
of outperforming the entire network, so it's always better to connect first and then mine.

In real Bitcoin, the same principle applies. That's why mining pools exist —
miners pool their power to have a better chance of finding a block. Solo mining
on a single computer is practically meaningless today.

## 9. Peer-to-Peer Network — Topology

```mermaid
graph TD
    A["Node A<br/>192.168.1.100:9333<br/>(LAN)"] <-->|TCP| B["Node B<br/>192.168.1.110:9333<br/>(LAN)"]
    A <-->|TCP| C["Node C<br/>100.64.0.2:9333<br/>(Tailscale/VPN)"]
    B <-->|TCP| C

    style A fill:#25d,stroke:#333,color:#fff
    style B fill:#25d,stroke:#333,color:#fff
    style C fill:#d92,stroke:#333,color:#fff
```

Nodes connect directly via TCP. On LAN via local IP,
via VPN (Tailscale, WireGuard) via VPN IP address.
No tunnel or special configuration is needed.

**Important**: between two nodes there should be only one connection.
Connecting via two paths (LAN + VPN) causes duplicate messages.

## 10. Money Flow — Example

```mermaid
flowchart LR
    subgraph "Block #1 (mined by Bob)"
        CB1["COINBASE → Bob: 50"]
    end

    subgraph "Block #2 (mined by Arcana)"
        CB2["COINBASE → Arcana: 50 + 1 fee = 51"]
        TX1["Bob → Arcana: 10 (fee: 1)"]
    end

    subgraph "Block #3 (mined by Bob)"
        CB3["COINBASE → Bob: 50 + 2 fees = 52"]
        TX2["Arcana → Rebeca: 5 (fee: 1)"]
        TX3["Arcana → Bob: 3 (fee: 1)"]
    end

    subgraph "Balances after Block #3"
        ZA["Bob: 50 - 10 - 1 + 52 + 3 = 94"]
        ZB["Arcana: 51 + 10 - 5 - 1 - 3 - 1 = 51"]
        ZC["Rebeca: 5"]
    end

    style ZA fill:#2d5,stroke:#333
    style ZB fill:#25d,stroke:#333
    style ZC fill:#d92,stroke:#333
```

## 11. Why Fees Are Important

```mermaid
flowchart TD
    TX["Transaction sent"] --> MP["Waits in mempool"]
    MP --> Q{"Is someone mining?"}
    Q -->|No| WAIT["TX waits forever...<br/>Balances don't change"]
    Q -->|Yes| MINE["Miner picks TXs from mempool"]
    MINE --> FEE{"Does TX have a fee?"}
    FEE -->|"High fee"| PRIORITY["Included with priority"]
    FEE -->|"Low fee"| LATER["Included later"]
    FEE -->|"No fee"| SKIP["Ignored (min. fee: 1)"]
    PRIORITY --> CONFIRM["TX confirmed in block"]
    LATER --> CONFIRM

    style WAIT fill:#d52,stroke:#333
    style SKIP fill:#d52,stroke:#333
    style CONFIRM fill:#2d5,stroke:#333
    style PRIORITY fill:#2d5,stroke:#333
```

## 12. Transaction Structure and Signing

```mermaid
flowchart TD
    subgraph "Transaction Creation"
        S["sender: abc5f7e1..."]
        R["receiver: 9314ff8b..."]
        AM["amount: 10"]
        FE["fee: 1"]
    end

    S & R & AM & FE --> HASH["SHA-256(sender + receiver + amount + fee)"]
    HASH --> TXH["tx_hash: d4e5f6..."]

    subgraph "Signing"
        PK["Private key (Ed25519)"]
        PK --> SIGN["Ed25519 Sign(tx_hash)"]
        TXH --> SIGN
        SIGN --> SIG["signature: a1b2c3..."]
    end

    subgraph "Verification"
        ADDR["sender address = public key"]
        ADDR --> VER["Ed25519 Verify(tx_hash, signature, public_key)"]
        TXH --> VER
        SIG --> VER
        VER --> OK{"Valid?"}
    end

    style OK fill:#2d5,stroke:#333
```

## 13. Merkle Tree (Real Bitcoin) vs. MiniCoin

```mermaid
graph TD
    subgraph "Bitcoin — Merkle Tree"
        ROOT["Root Hash (in block header)"]
        HAB["Hash(A+B)"]
        HCD["Hash(C+D)"]
        HA["Hash(TX A)"]
        HB["Hash(TX B)"]
        HC["Hash(TX C)"]
        HD["Hash(TX D)"]

        ROOT --> HAB
        ROOT --> HCD
        HAB --> HA
        HAB --> HB
        HCD --> HC
        HCD --> HD
    end

    subgraph "MiniCoin — direct concatenation"
        BLOCK["SHA-256(index + timestamp + prev_hash + nonce + hash_A + hash_B + hash_C + hash_D)"]
    end

    style ROOT fill:#2d5,stroke:#333
    style BLOCK fill:#d92,stroke:#333
```

Merkle tree allows verifying a single TX without downloading the entire block (SPV proof).
MiniCoin doesn't need this — every node has the entire blockchain.
