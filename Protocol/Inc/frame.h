#ifndef PROTOCOL_FRAME_H
#define PROTOCOL_FRAME_H

#include <stdint.h>
#include "opcodes.h"

/* Frame format (packed):
 * START (0xAA) | VERSION (1) | OPCODE (1) | LENGTH (1) | PAYLOAD (N) | CRC16 (2)
 */

#pragma pack(push,1)
typedef struct {
    uint8_t start;    /* 0xAA */
    uint8_t version;  /* protocol version */
    uint8_t opcode;   /* from opcodes.h */
    uint8_t length;   /* payload length */
    /* payload follows */
} protocol_header_t;
#pragma pack(pop)

/* CRC helper prototype */
uint16_t protocol_crc16(const uint8_t *data, uint32_t len);

#endif /* PROTOCOL_FRAME_H */
