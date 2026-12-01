
# Command-Word Packer + CRC-8

A portable C23 project demonstrating fixed-width binary command encoding, decoding, byte serialization, and CRC-8 error detection.

**Status:** All core functionality is implemented and tested, including command-field validation, safe numeric parsing, packing, unpacking, canonical byte serialization, bit-by-bit CRC-8, lookup-table CRC-8, and checksum agreement verification. Final build configuration and project verification are pending.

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

Two implementations are provided: bit-by-bit and lookup-table.

### Bit-by-Bit Algorithm

The algorithm initializes an eight-bit remainder to zero and processes each input byte in order.

Each byte is XORed into the current remainder. Eight bit-processing iterations then shift the remainder left and conditionally apply polynomial feedback using XOR with `0x07`.

Explicit masking and unsigned arithmetic maintain the eight-bit remainder.

### Lookup-Table Algorithm

The lookup-table implementation replaces the eight bit-processing iterations per byte with a precomputed table lookup.

The table contains 256 constant eight-bit values, corresponding to every possible result of XORing the current remainder with the next input byte.

Each table entry is the polynomial remainder of its index multiplied by x^8, divided by the generator polynomial x^8 + x^2 + x + 1 over GF(2).

The remainder is updated using:

```c
uint8_t index = (uint8_t)(remainder ^ data[i]);
remainder = crc8_lut[index];
```

The fixed table is private to the CRC translation unit and requires no runtime initialization or mutable global state.

### Algorithm Trade-Offs

| Property | Bit-by-Bit | Lookup-Table |
|---|---|---|
| Time complexity | O(n) | O(n) |
| Auxiliary space complexity | O(1) | O(1) |
| Additional table storage | None | 256 bytes |
| Processing per input byte | 8 bit iterations | 1 table lookup |
| Runtime table initialization | None | None |

Both algorithms process the same canonical byte sequence and produce the same CRC-8 result.

The lookup-table implementation trades additional constant data storage for fewer repeated computational operations. Actual performance depends on the compiler and target architecture and has not been benchmarked.

The CRC interfaces accept a read-only byte buffer and its length. They do not depend on command-word encoding, host byte order, or CLI formatting.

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

Both implementations are verified against known-answer vectors and each other.

CRC provides error detection. It does not provide cryptographic authentication, encryption, or guaranteed detection of every possible corruption.

## Architecture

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

Both pack and unpack produce the encoded 32-bit word, decoded fields, canonical serialized bytes, both CRC-8 values, and checksum agreement status.

Checksum agreement is verified before any successful report is printed. If the two implementations disagree, the application reports an internal error.

### Usage Examples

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
crc8-table: 0xD3
crc8-match: yes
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
crc8-table: 0xD3
crc8-match: yes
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
crc8-table: 0xDE
crc8-match: yes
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
crc8-table: 0xE3
crc8-match: yes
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

An internal CRC disagreement produces the following standard-error message with no standard output:

```text
error: CRC implementation mismatch
```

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
- Pack/unpack and unpack/pack round-trip verification
- Independent sweeps of every valid value in each command field
- Known-answer byte serialization
- Most-significant-first byte ordering
- Independent sweeps of every possible byte value at each byte position
- Standard CRC-8/SMBUS check vector
- Empty and single-byte CRC inputs
- Intermediate CRC remainders at byte boundaries
- Known-answer command-byte CRC values
- Exhaustive single-byte and two-byte CRC equivalence
- CRC equivalence across multiple input lengths
- Exact CLI output, error messages, and exit statuses

The command-word tests perform 65,664 round-trip loop iterations across four independent field sweeps.

Serialization tests include seven known-answer vectors and 1,024 byte-position sweep iterations.

The CRC unit tests evaluate 66,079 assertions per build:

- 30 known-answer assertions across both implementations
- 256 single-byte equivalence assertions
- 65,536 two-byte equivalence assertions
- 257 equivalence assertions for input lengths from 0 to 256 bytes

The CLI integration suite contains 32 test cases.

Unit tests and CLI integration tests are executed against debug and optimized builds with assertions enabled.

A Makefile providing standardized build and test targets will be introduced during final integration.

Successful tests and sanitizer runs provide evidence of correctness but do not prove the absence of all defects or undefined behavior.

## License

Licensed under the MIT License. See [LICENSE](LICENSE).
