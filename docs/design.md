
# Technical Design Specification

## 1. Purpose and Scope

The Command-Word Packer + CRC-8 project implements a fixed-width binary command format and two equivalent CRC-8 computation algorithms.

The project demonstrates low-level C programming techniques relevant to instruction encoding, compiler infrastructure, binary protocols, and software-hardware interfaces.

The command format is educational. It does not represent an existing hardware instruction set or accelerator protocol.

## 2. System Requirements

The application shall:

1. Parse and validate unsigned decimal command fields.
2. Encode valid fields into a 32-bit unsigned command word.
3. Parse hexadecimal command words.
4. Decode words into their original fields.
5. Serialize words into four canonical octets.
6. Compute CRC-8 using bitwise and lookup-table implementations.
7. Verify agreement between the two CRC implementations.
8. Produce deterministic reports and error messages.
9. Provide automated debug and optimized build configurations.
10. Verify normal execution and internal failure paths.

## 3. Binary Command Format

| Field | Bits | Width | Maximum | Positioned Mask |
|---|---|---|---|---|
| Opcode | 31-26 | 6 | 63 | `0xFC000000` |
| Destination | 25-21 | 5 | 31 | `0x03E00000` |
| Source | 20-16 | 5 | 31 | `0x001F0000` |
| Immediate | 15-0 | 16 | 65535 | `0x0000FFFF` |

All fields are unsigned.

The field masks are pairwise disjoint and collectively cover all 32 bits.

Their bitwise OR is `0xFFFFFFFF`.

Every possible 32-bit unsigned value is structurally valid.

### 3.1 Packing

For validated field values:

```text
word = (opcode << 26)
     | (dst    << 21)
     | (src    << 16)
     | imm
```

Validation occurs before packing.

The implementation does not silently truncate invalid field values.

Example:

```text
opcode = 3
dst    = 2
src    = 1
imm    = 42

opcode contribution = 0x0C000000
dst contribution    = 0x00400000
src contribution    = 0x00010000
imm contribution    = 0x0000002A

word                = 0x0C41002A
```

### 3.2 Unpacking

```text
opcode = (word >> 26) & 0x3F
dst    = (word >> 21) & 0x1F
src    = (word >> 16) & 0x1F
imm    =  word        & 0xFFFF
```

For every valid field tuple, unpacking its packed representation recovers the original fields.

For every 32-bit word, packing its decoded fields reconstructs the original word.

## 4. Canonical Byte Representation

The serialized representation contains exactly four octets in most-significant-first order.

```text
byte[0] = (word >> 24) & 0xFF
byte[1] = (word >> 16) & 0xFF
byte[2] = (word >>  8) & 0xFF
byte[3] =  word        & 0xFF
```

Each extracted value is converted to `uint8_t`.

Example:

```text
Word:  0x0C41002A
Bytes: 0C 41 00 2A
```

The implementation does not inspect the native memory representation of `uint32_t`.

It does not serialize an entire structure, including potential padding.

Only the four array elements in `command_bytes.data` constitute the serialized command.

## 5. CRC Specification

The project uses CRC-8/SMBUS.

| Parameter | Value |
|---|---|
| Width | 8 |
| Polynomial | `0x07` |
| Initial remainder | `0x00` |
| Input reflection | False |
| Output reflection | False |
| Final XOR | `0x00` |
| Check | `0xF4` |

The generator polynomial over GF(2) is:

```text
G(x) = x^8 + x^2 + x + 1
```

Its full binary representation is `0x107`.

The implementation uses `0x07` for feedback because the highest-degree term is removed by maintaining an eight-bit remainder.

CRC computation processes the canonical bytes in their defined order.

### 5.1 Bitwise Algorithm

Initialize the remainder to zero.

For every input byte:

1. XOR the byte with the current remainder.
2. Repeat eight times:
   - Inspect the most significant remainder bit.
   - Shift the remainder left.
   - Apply XOR feedback with `0x07` if the inspected bit was set.
   - Retain the lowest eight bits.
3. Continue with the next input byte.

The final remainder is the CRC result.

### 5.2 Lookup-Table Algorithm

Let T[i] represent the remainder obtained by processing the single byte i from initial remainder zero.

The fixed table contains T[i] for every i from 0 through 255.

Equivalently, T[i] is the remainder of the polynomial represented by i, multiplied by x^8, divided by G(x) over GF(2).

For each input byte B and current remainder R:

```text
R_next = T[R XOR B]
```

The XOR index is always representable by `uint8_t`, so it is within the bounds of the 256-entry array.

### 5.3 Algorithm Equivalence

Both implementations begin with remainder zero.

For any current remainder and input byte, the table entry represents the same eight bit-processing iterations performed by the bitwise implementation.

Therefore, if both implementations have the same remainder before processing a byte, they produce the same next remainder.

By induction over the input sequence, both implementations produce the same final result, provided the table and transition logic are correct.

### 5.4 Example Trace

For the bytes `0C 41 00 2A`:

| Input Byte | Previous Remainder | XOR Index | Next Remainder |
|---|---|---|---|
| `0C` | `00` | `0C` | `24` |
| `41` | `24` | `65` | `3C` |
| `00` | `3C` | `3C` | `B4` |
| `2A` | `B4` | `9E` | `D3` |

The expected final checksum is `0xD3`.

### 5.5 Complexity

Both algorithms process n bytes in O(n) time with O(1) auxiliary space.

The table implementation requires 256 bytes of constant table data.

The table replaces repeated arithmetic and feedback operations with indexed memory accesses.

No measured performance comparison is claimed.

## 6. Module Architecture

```text
                 CLI arguments
                       |
                       v
                   main.c
                  /   |   \
                 /    |    \
                v     v     v
         cli_parse  command_word  crc8
                |       |          |
                v       v          v
          parsed values word     checksum
                        |
                        v
                 canonical bytes
```

The CLI coordinates computation and reporting.

The command-word module has no dependency on the CRC module or CLI.

The CRC module accepts arbitrary readable byte sequences and has no dependency on command-word encoding.

Numeric parsing is an internal CLI support component.

### 6.1 Public Command-Word Interface

Defined in `include/command_word.h`.

| Function | Contract |
|---|---|
| `command_opcode_valid` | Test the opcode range |
| `command_dst_valid` | Test the destination range |
| `command_src_valid` | Test the source range |
| `command_imm_valid` | Test the immediate range |
| `command_fields_valid` | Test all four field ranges |
| `command_pack` | Validate and encode fields through an output pointer |
| `command_unpack` | Decode a word into a returned `command_fields` value |
| `command_serialize` | Return the canonical byte array in a `command_bytes` value |

`command_pack` returns false for invalid fields or a null output pointer.

On failure, it does not modify the output object.

On success, the output pointer must designate a valid writable `uint32_t` object.

Unpacking and serialization accept every possible `uint32_t` value.

### 6.2 Public CRC Interface

Defined in `include/crc8.h`.

```c
uint8_t crc8_bitwise(const uint8_t *data, size_t length);
uint8_t crc8_table(const uint8_t *data, size_t length);
```

Both functions return an eight-bit CRC result.

When length is nonzero, data must designate a readable sequence of at least length bytes.

A null pointer is permitted when length is zero.

Neither function modifies the supplied data.

Neither function performs allocation or takes ownership of the input buffer.

### 6.3 Internal Numeric Parsing Interface

Defined in `src/cli_parse.h`.

```c
cli_parse_status cli_parse_decimal(
    const char *text,
    uint32_t maximum,
    uint32_t *result);

cli_parse_status cli_parse_hex_word(
    const char *text,
    uint32_t *result);
```

The parser returns one of:

- `CLI_PARSE_OK`
- `CLI_PARSE_SYNTAX_ERROR`
- `CLI_PARSE_RANGE_ERROR`

Null input and output pointers are rejected.

Non-null input pointers must designate valid null-terminated strings.

Successful parsing writes the result through a valid writable output pointer.

Failed parsing leaves the output object unchanged.

Decimal parsing validates the entire string before interpreting its numeric value.

For each decimal digit, the next value is checked against the supplied maximum before multiplication and addition.

Hexadecimal parsing permits one to eight digits after the lowercase `0x` prefix, preventing accumulation beyond the 32-bit representation.

## 7. CLI Contract

### 7.1 Commands

```text
c-command-word-crc8 pack <opcode> <dst> <src> <imm>
c-command-word-crc8 unpack <word>
c-command-word-crc8 --help
```

Pack requires exactly four fields.

Unpack requires exactly one hexadecimal word.

Help accepts no additional arguments.

Decimal fields contain digits only. Signs, whitespace, fractions, and hexadecimal notation are rejected.

Leading decimal zeros are accepted.

Hexadecimal words begin with lowercase `0x`, followed by one to eight hexadecimal digits. The hexadecimal digits may use either case.

### 7.2 Successful Output

Both pack and unpack produce exactly six lines:

```text
word: 0x0C41002A
fields: opcode=3 dst=2 src=1 imm=42
bytes: 0C 41 00 2A
crc8-bitwise: 0xD3
crc8-table: 0xD3
crc8-match: yes
```

The word uses exactly eight uppercase hexadecimal digits.

Each serialized byte and CRC uses exactly two uppercase hexadecimal digits.

Decoded fields use decimal notation without unnecessary leading zeros.

The report terminates with a newline.

Checksums are compared before any successful report is emitted.

### 7.3 Help Output

```text
Usage:
  c-command-word-crc8 pack <opcode> <dst> <src> <imm>
  c-command-word-crc8 unpack <word>
  c-command-word-crc8 --help
Fields: unsigned decimal; opcode=0..63 dst=0..31 src=0..31 imm=0..65535
Word: 0x followed by 1..8 hexadecimal digits
```

### 7.4 Error Output

| Condition | Standard Error |
|---|---|
| Missing or unknown command | `error: expected pack, unpack, or --help` |
| Incorrect pack argument count | `error: pack requires exactly 4 fields` |
| Incorrect unpack argument count | `error: unpack requires exactly 1 word` |
| Extra help arguments | `error: --help takes no arguments` |
| Invalid decimal syntax | `error: {FIELD} must contain decimal digits only` |
| Decimal value outside range | `error: {FIELD} out of range (0..{MAX})` |
| Invalid hexadecimal word | `error: word must be 0x followed by 1 to 8 hexadecimal digits` |
| CRC disagreement | `error: CRC implementation mismatch` |
| Unexpected packing failure | `error: internal command encoding failure` |

`FIELD` is opcode, dst, src, or imm.

`MAX` is the corresponding maximum field value.

Errors terminate with a newline and produce no successful report on standard output.

The first applicable error is reported.

Pack fields are validated from left to right. Within each field, malformed syntax takes precedence over range errors.

### 7.5 Exit Status

| Status | Meaning |
|---|---|
| 0 | Success |
| 1 | Input or usage error |
| 2 | Internal computation failure |

These numeric statuses are the application's CLI convention on its supported environments.

The contract assumes functioning standard output and standard error streams. Comprehensive operating-system I/O failure recovery is outside the project scope.

## 8. Correctness Invariants

The implementation maintains the following invariants:

1. Fields are validated before packing.
2. Each packed field occupies its assigned non-overlapping bit range.
3. Decoding reverses valid encoding.
4. Every serialized element is an eight-bit value.
5. Serialization is independent of host byte order.
6. CRC input consists of the canonical serialized bytes.
7. Every CRC table index is between 0 and 255.
8. Failed parsing and packing preserve output objects.
9. Input errors are detected before internal computation.
10. Both checksums must agree before a successful report is printed.
11. Fault-injection code is excluded from normal application binaries.

## 9. Memory and Ownership

The application uses fixed-size local objects and a constant CRC lookup table.

It requires no explicit dynamic allocation.

The CRC interfaces borrow their input buffers for the duration of each function call.

The command-word and parsing interfaces borrow their output pointers for the duration of each call.

No ownership is transferred.

The lookup table has static storage duration and internal linkage. Its placement in a particular executable section is implementation-specific.

## 10. Build Configuration

The Makefile supports configurable compiler and language-standard selection.

Debug configuration:

```text
-O0 -g -fsanitize=address,undefined
-fno-sanitize-recover=undefined
```

Release configuration:

```text
-O2
```

Common diagnostics:

```text
-Wall -Wextra -Wpedantic -Wconversion
```

Unit-test builds explicitly undefine `NDEBUG` to retain assertions.

Source files, headers, and the Makefile are tracked as build dependencies.

The generated build directory is an order-only prerequisite.

Fault-injection builds compile `main.c` separately with test-only function substitutions before linking against the real computation modules and test doubles.

All generated artifacts are stored in `build/`.

## 11. Verification Strategy

### 11.1 Command-Word Tests

Verify:

- Valid and invalid field ranges
- Known-answer encoding and decoding
- Null output-pointer rejection
- Output preservation on packing failure
- Both directions of round-trip conversion
- Independent sweeps of all valid field values
- Known-answer serialization
- Every possible byte value at each byte position

The field sweeps contain 65,664 round-trip loop iterations.

The serialization tests include seven known-answer vectors and 1,024 byte-position sweep iterations.

### 11.2 Parser Tests

Verify valid decimal and hexadecimal inputs, malformed strings, leading zeros, maximum values, overflow prevention, and output preservation.

### 11.3 CRC Tests

| Category | Assertions Per Configuration |
|---|---:|
| Known-answer assertions | 30 |
| Single-byte equivalence | 256 |
| Two-byte equivalence | 65,536 |
| Variable-length equivalence | 257 |
| Total | 66,079 |

Known-answer vectors establish agreement with the intended CRC specification.

The exhaustive single-byte and two-byte sweeps verify agreement between implementations.

Variable-length tests verify repeated remainder updates.

### 11.4 Normal CLI Tests

The normal CLI integration suite contains 44 cases.

It compares exact standard output, standard error, and exit status.

Coverage includes successful commands, help, missing arguments, unknown commands, minimum and maximum field values, malformed syntax, range errors, and error precedence.

### 11.5 Internal-Error Tests

The fault-injection suite contains five cases.

Test-only function substitutions:

- Reject valid packing requests with opcode 63.
- Flip the lowest bit of the real lookup-table CRC result.

The suite verifies:

| Scenario | Expected Exit |
|---|---:|
| Pack CRC disagreement | 2 |
| Unpack CRC disagreement | 2 |
| Internal packing failure | 2 |
| Invalid decimal input | 1 |
| Invalid hexadecimal input | 1 |

Each scenario requires the exact expected error message and empty standard output.

Fault-injection executables are separate from normal application executables.

### 11.6 Continuous Integration

GitHub Actions runs the Makefile test workflow on Ubuntu 24.04 using Clang 18 in C2x mode.

The workflow enables `-Werror` and verifies shell script syntax and shebang placement.

CI runs on pushes and pull requests targeting main, with manual execution also supported.

## 12. Portability

The primary development environment is macOS on AArch64 using Homebrew Clang 22.

The CI configuration targets x86-64 Linux.

The implementation requires exact-width eight-bit and 32-bit unsigned integer types.

Explicit numerical operations avoid reliance on native endianness, structure padding, implementation-defined C bit-field layout, or unaligned typed memory access.

Direct testing on a big-endian architecture has not been performed.

The sanitizer and build configuration depend on compatible compiler and operating-system tooling.

## 13. Design Decisions and Trade-Offs

| Decision | Rationale |
|---|---|
| Fixed-width unsigned integers | Explicit representation and range |
| Masks and shifts | Predictable binary field placement |
| Validation before packing | Reject rather than truncate |
| Two-pass decimal parsing | Preserve syntax-error precedence |
| Canonical byte ordering | Independent of host representation |
| Bitwise CRC | Transparent reference computation |
| Fixed lookup table | Replace repeated computation |
| Dual CRC computation | Detect implementation disagreement |
| Separate computation modules | Reuse and independent testing |
| Test-only function substitution | Exercise defensive failure paths |
| Debug and release tests | Verify instrumented and optimized builds |
| One Makefile for local and CI builds | Avoid duplicated build logic |

## 14. Limitations

The project does not implement actual accelerator execution, hardware register access, instruction-set semantics, network transport, or a received-checksum validation protocol.

CRC agreement does not establish that the original input has not been corrupted.

Both implementations could contain a common defect. Known-answer testing reduces this risk but does not eliminate it.

CRC does not provide cryptographic authentication.

No performance benchmark has been performed.

The tests do not enumerate every possible 32-bit command word or every possible byte sequence.

Passing tests and sanitizer runs provide empirical evidence rather than a formal proof of complete correctness.

## 15. References

- C language reference: https://en.cppreference.com/w/c
- CRC-8/SMBUS parameters: https://reveng.sourceforge.io/crc-catalogue/all.htm#crc.cat.crc-8-smbus
- Clang AddressSanitizer: https://clang.llvm.org/docs/AddressSanitizer.html
- Clang UndefinedBehaviorSanitizer: https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html
- GNU Make manual: https://www.gnu.org/software/make/manual/
- GitHub Actions documentation: https://docs.github.com/en/actions
