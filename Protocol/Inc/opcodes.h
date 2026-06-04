#ifndef OPCODES_H
#define OPCODES_H

/* Namespaced opcodes for STM32 <-> RPi4 protocol */
#define OPCODE_CMD_BASE   0x10
#define OPCODE_DATA_BASE  0x40
#define OPCODE_ACK_BASE   0x80
#define OPCODE_ERR_BASE   0xC0

/* Examples */
#define CMD_PING          (OPCODE_CMD_BASE + 0x01)
#define CMD_SLEEP         (OPCODE_CMD_BASE + 0x02)
#define CMD_SHUTDOWN      (OPCODE_CMD_BASE + 0x03)

#define DATA_SENSOR_RAIN  (OPCODE_DATA_BASE + 0x01)
#define DATA_STATUS_HEART (OPCODE_DATA_BASE + 0x02)
#define DATA_WCET_STATS   (OPCODE_DATA_BASE + 0x03)

#define ACK_OK            (OPCODE_ACK_BASE + 0x01)

#define ERR_CRC           (OPCODE_ERR_BASE + 0x01)

#endif /* OPCODES_H */
