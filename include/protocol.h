/*
 * protocol.h — Serialization and deserialization of network messages.
 *
 * Messages are transmitted as JSON strings terminated by newline.
 * This module converts between C structures and JSON format.
 * JSON parsing is manual (no external library) to minimize dependencies.
 */

#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "block.h"
#include "chain.h"
#include "net.h"

/*
 * Serializes a block to a JSON string.
 * The caller must free the returned string via free().
 * Returns NULL on error.
 */
char *protocol_serialize_block(const block_t *block);

/*
 * Deserializes a block from a JSON string.
 * Returns 0 on success, -1 on error.
 */
int protocol_deserialize_block(const char *json, block_t *block);

/*
 * Serializes a transaction to a JSON string.
 */
char *protocol_serialize_tx(const tx_t *tx);

/*
 * Deserializes a transaction from a JSON string.
 */
int protocol_deserialize_tx(const char *json, tx_t *tx);

/*
 * Serializes the entire blockchain to JSON.
 */
char *protocol_serialize_chain(const blockchain_t *chain);

/*
 * Deserializes a blockchain from JSON.
 */
int protocol_deserialize_chain(const char *json, blockchain_t *chain);

/*
 * Serializes a network message (type + payload) to JSON.
 * Format: {"type": <int>, "payload": <json>}\n
 */
char *protocol_serialize_msg(msg_type_t type, const char *payload);

/*
 * Parses the message type from a JSON string.
 * Returns the message type; payload is written to out_payload (must be freed).
 */
msg_type_t protocol_parse_msg(const char *json, char **out_payload);

#endif /* PROTOCOL_H */
