# Protocol module

This module defines a simple framed protocol between the STM32 and a remote host (RPi4).

Frame format (packed):
- START (0xAA)
- VERSION (1)
- OPCODE (1)
- LENGTH (1)
- PAYLOAD (N)
- CRC16 (2) — CRC16 over header+payload

Files:
- `frame.h` : struct and CRC prototype
- `opcodes.h` : namespaced opcode definitions
- `protocol.h` : public API
- `protocol_uart.c` : HAL UART implementation (blocking)

Usage:
- Call `protocol_init()` from `App` or BSP after UART init.
- Use `protocol_send()` / `protocol_receive()` for exchanges.

Notes:
- CRC function uses CRC16-IBM polynomial 0xA001.
- Keep `opcodes.h` synchronized between STM32 and RPi4.
