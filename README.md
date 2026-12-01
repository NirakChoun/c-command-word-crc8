
# Command-Word Packer + CRC-8

A portable C23 project demonstrating fixed-width binary command encoding, decoding, byte serialization, and CRC-8 error detection.

**Status:** Implementation in progress. Command-field validation, safe numeric parsing, CLI dispatch, input-error handling, 32-bit command-word packing, unpacking, round-trip verification, canonical byte serialization, and bit-by-bit CRC-8 computation are implemented and tested. The lookup-table CRC implementation and final integration are pending.

## Motivation

Low-level software often represents commands as compact binary words. This project explores the same fundamental mechanisms used in instruction encoding, binary protocols, and software-hardware interfaces.

The goal is to practice correct integer operations, explicit data representations, defensive validation, modular C design, and automated verification.

This is an educational command-format utility, not a hardware driver, assembler, or instruction-set simulator.

## Command Format

The project uses a 32-bit unsigned command word.

| Field | Bits | Width | Valid Range |
|---|---|---|---|
| Opcode | 31-26 | 6 | 0-63 |
| Destination | 25-21 | 5 | 0-31 |
| Source | 20-16 | 5 | 0-31 |
| Immediate | 15-0 | 16 | 0-65535 |

Fields are validated before packing. Packing uses explicit left shifts and bitwise OR to combine non-overlapping fields. Unpacking uses right shifts and masks to recover the original fields.

Invalid field values are rejected rather than silently truncated or masked into the permitted range.

Every 32-bit unsigned word is structurally valid in this command format. Packing and unpacking are verified using known-answer vectors and round-trip tests.

## Byte Serialization

Commands are serialized into four octets, most-significant byte first.

Example:

- Fields: opcode=3, dst=2, src=1, imm=42
- Packed word: `0x0C41002A`
- Serialized bytes: `0C 41 00 2A`
- CRC-8: `0xD3`

Serialization uses explicit right shifts, masks, and narrowing conversions to extract individual octets.

| Array Index | Word Bits | Example Byte |
|---|---|---|
| 0 | 31-24 | `0C` |
| 1 | 23-16 | `41` |
| 2 | 15-8 | `00` |
| 3 | 7-0 | `2A` |

The serialized byte sequence is independent of host byte order.

The serializer returns a structure containing a four-element `uint8_t` array. Only the array contents represent the canonical serialized bytes. The native memory representation of the integer or structure is not used for serialization or CRC computation.

## CRC Specification

The project uses CRC-8/SMBUS:

- Width: 8 bits
- Polynomial: `0x07`
- Initial remainder: `0x00`
- Input reflection: false
- Output reflection: false
- Final XOR: `0x00`
- Check vector: `"123456789"` -> `0xF4`

The bit-by-bit implementation is complete. A lookup-table implementation will be introduced in the next stage.

### Bit-by-Bit Algorithm

The algorithm initializes an eight-bit remainder to zero and processes each input byte in order.

Each byte is XORed into the current remainder. Eight bit-processing iterations then shift the remainder left and conditionally apply polynomial feedback using XOR with `0x07`.

Explicit masking and unsigned arithmetic maintain the eight-bit remainder.

For an input of n bytes, the algorithm performs 8n bit-processing iterations, with O(n) time complexity and O(1) auxiliary space complexity.

The CRC interface accepts a read-only byte buffer and its length. It does not depend on command-word encoding, host byte order, or CLI formatting.

### Known-Answer Vectors

| Input | Expected CRC-8 |
|---|---|
| Empty input | `0x00` |
| ASCII `"123456789"` | `0xF4` |
| `00 00 00 00` | `0x00` |
| `0C 41 00 2A` | `0xD3` |
| `FF FF FF FF` | `0xDE` |
| `12 34 56 78` | `0x1C` |
| `01 02 03 04` | `0xE3` |

The lookup-table implementation will be tested against known-answer vectors and the bit-by-bit implementation.

CRC provides error detection. It does not provide cryptographic authentication, encryption, or guaranteed detection of every possible corruption.

## Planned Architecture

- `include/` - Public C interfaces
- `src/` - Command-word logic, CRC algorithms, CLI
- `tests/` - Unit and integration tests
- `docs/` - Architecture and design specifications
- `build/` - Generated executables and debugging artifacts
- `compile_flags.txt` - Compilation flags for clangd
- `Makefile` - Planned debug, release, and test build targets

Core computation is separated from command-line input, output formatting, and error reporting.

The command-word and CRC modules expose independent, reusable interfaces.

Generated build artifacts are excluded from version control.

See [Design Specification](docs/design.md) for the complete technical contract.

## CLI

The executable supports:

- `pack <opcode> <dst> <src> <imm>`
- `unpack <word>`
- `--help`

Both pack and unpack currently produce the encoded 32-bit word, decoded fields, canonical serialized bytes, and bit-by-bit CRC-8.

The lookup-table CRC value and agreement verification will be introduced in the next implementation stage.

### Current Usage Examples

Pack a valid command:

```sh
./build/c-command-word-crc8 pack 3 2 1 42
```

Expected output:

```text
word: 0x0C41002A
fields: opcode=3 dst=2 src=1 imm=42
bytes: 0C 41 00 2A
crc8-bitwise: 0xD3
```

Unpack a command word:

```sh
./build/c-command-word-crc8 unpack 0x0C41002A
```

Expected output:

```text
word: 0x0C41002A
fields: opcode=3 dst=2 src=1 imm=42
bytes: 0C 41 00 2A
crc8-bitwise: 0xD3
```

Pack the maximum permitted field values:

```sh
./build/c-command-word-crc8 pack 63 31 31 65535
```

Expected output:

```text
word: 0xFFFFFFFF
fields: opcode=63 dst=31 src=31 imm=65535
bytes: FF FF FF FF
crc8-bitwise: 0xDE
```

Unpack a word with distinct byte values:

```sh
./build/c-command-word-crc8 unpack 0x01020304
```

Expected output:

```text
word: 0x01020304
fields: opcode=0 dst=8 src=2 imm=772
bytes: 01 02 03 04
crc8-bitwise: 0xE3
```

Attempt to pack an invalid opcode:

```sh
./build/c-command-word-crc8 pack 64 2 1 42
```

Expected standard error:

```text
error: opcode out of range (0..63)
```

Display command-line usage:

```sh
./build/c-command-word-crc8 --help
```

### Exit Status

| Status | Meaning |
|---|---|
| 0 | Successful operation |
| 1 | Invalid command-line input |
| 2 | Internal failure |

Normal results and help information are written to standard output. Error messages are written to standard error.

## Development and Verification

Implementation proceeds incrementally through validation, encoding, decoding, serialization, CRC algorithms, and automated testing.

### Toolchain

The primary development toolchain is LLVM 22 Clang, installed through Homebrew on macOS (Apple Silicon).

The project targets C23. Other compatible Clang toolchains may be used, including those that require the `-std=c2x` spelling.

The implementation requires the exact-width unsigned integer types `uint8_t` and `uint32_t`.

Homebrew LLVM is used for local development because AddressSanitizer encountered a runtime issue with the installed Apple Clang toolchain.

### Compiler Diagnostics

Required warning flags:

```text
-Wall -Wextra -Wpedantic -Wconversion
```

### Debug Configuration

Debug builds use:

```text
-O0 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined
```

AddressSanitizer and UndefinedBehaviorSanitizer help detect memory-access errors and supported classes of undefined behavior during testing.

### Release Configuration

Release builds use:

```text
-O2
```

Optimized builds are tested to verify that the expected functionality is preserved under compiler optimization.

### Testing

The current test suites cover:

- Command-field range validation
- Safe decimal and hexadecimal parsing
- Numeric overflow prevention
- Malformed command-line input
- Argument-count validation
- Command dispatch and help output
- Minimum and maximum command-field values
- Individual command-field bit positions
- Known-answer command-word encoding and decoding
- Output preservation when packing fails
- Null output-pointer rejection
- Pack/unpack round-trip verification
- Unpack/pack round-trip verification
- Independent sweeps of every valid value in each command field
- Known-answer byte serialization
- Most-significant-first byte ordering
- Independent sweeps of every possible byte value at each byte position
- Standard CRC-8/SMBUS check vector
- Empty and single-byte CRC inputs
- Intermediate CRC remainders at byte boundaries
- Known-answer command-byte CRC values
- Exact CLI output, error messages, and exit statuses

The command-word tests perform 65,664 round-trip loop iterations across four independent field sweeps. These sweeps cover every valid value of each individual field, rather than every possible combination of all four fields.

Serialization tests include seven known-answer vectors and 1,024 byte-position sweep iterations.

The bit-by-bit CRC unit tests contain 15 assertions.

The CLI integration suite contains 32 test cases.

Unit tests and CLI integration tests are executed against debug and optimized builds.

A Makefile providing standardized build and test targets will be introduced in a later implementation stage.

Successful tests and sanitizer runs provide evidence of correctness but do not prove the absence of all defects or undefined behavior.

## License

Licensed under the MIT License. See [LICENSE](LICENSE).
