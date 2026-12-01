# Command-Word Packer + CRC-8

A portable C23 project demonstrating fixed-width binary command encoding, decoding, byte serialization, and CRC-8 error detection.

**Status:** Implementation in progress. Command-field validation, safe numeric parsing, command dispatch, help, and CLI input-error handling are implemented and tested. Command encoding, decoding, serialization, and CRC computation are pending.

## Motivation

Low-level software often represents commands as compact binary words. This project explores the same fundamental mechanisms used in instruction encoding, binary protocols, and software-hardware interfaces.

The goal is to practice correct integer operations, explicit data representations, defensive validation, modular C design, and automated verification.

This is an educational command-format utility, not a hardware driver, assembler, or instruction-set simulator.

## Command Format

The project uses a 32-bit unsigned command word.

| Field | Bits | Width | Valid range |
|---|---|---|---|
| Opcode | 31-26 | 6 | 0-63 |
| Destination | 25-21 | 5 | 0-31 |
| Source | 20-16 | 5 | 0-31 |
| Immediate | 15-0 | 16 | 0-65535 |

Fields are validated before packing. Packing and unpacking use explicit masks and shifts.

## Byte Serialization

Commands are serialized into four octets, most-significant byte first.

Example:

- Fields: opcode=3, dst=2, src=1, imm=42
- Packed word: `0x0C41002A`
- Serialized bytes: `0C 41 00 2A`
- Expected CRC-8: `0xD3`

Serialization is independent of host byte order.

## CRC Specification

The project uses CRC-8/SMBUS:

- Width: 8 bits
- Polynomial: `0x07`
- Initial remainder: `0x00`
- Input reflection: false
- Output reflection: false
- Final XOR: `0x00`
- Check vector: `"123456789"` -> `0xF4`

Two implementations are planned: bit-by-bit and lookup-table.

## Planned Architecture

- `include/` - Public C interfaces
- `src/` - Command-word logic, CRC algorithms, CLI
- `tests/` - Unit and integration tests
- `docs/` - Architecture and design specifications
- `Makefile` - Debug, release, and test builds

See [Design Specification](docs/design.md) for the complete technical contract.

## Planned CLI

The completed executable will support:

- `pack <opcode> <dst> <src> <imm>`
- `unpack <word>`
- `--help`

Command dispatch, argument validation, and help are implemented. Valid pack and unpack requests temporarily report that command execution is not implemented yet.

## Development and Verification

Implementation will proceed incrementally through validation, encoding, decoding, serialization, CRC algorithms, and automated testing.

The target toolchain is Apple Clang with C23 support or its supported `c2x` spelling.

Required warning flags:

`-Wall -Wextra -Wpedantic -Wconversion`

Planned debug builds use `-O0 -g -fsanitize=address,undefined`.

Planned release builds use `-O2`.

Build commands and test results will be documented after implementation and verification.

## License

Licensed under the MIT License. See [LICENSE](LICENSE).
