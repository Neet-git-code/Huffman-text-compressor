# Text Compression Tool — Huffman Coding (C++)

A lossless file compressor and decompressor built entirely from scratch in C++, implementing Huffman coding without relying on any external compression library. The project covers the full pipeline: frequency analysis, Huffman tree construction, code generation, manual bit-level packing, a custom binary file format, and decompression.

## Why Huffman Coding

Huffman coding is a greedy, entropy-based compression algorithm that assigns shorter binary codes to frequently occurring characters and longer codes to rare ones. Unlike fixed-length encodings (e.g., ASCII's 8 bits per character), this variable-length scheme reduces the average number of bits needed to represent a file, provided the input has non-uniform character frequencies.

## How It Works

1. **Frequency Analysis** — The input file is read in binary mode and the frequency of every byte value is counted.
2. **Huffman Tree Construction** — A min-heap (priority queue) repeatedly merges the two lowest-frequency nodes into a new parent node until a single tree remains. Characters with higher frequency end up closer to the root, giving them shorter codes.
3. **Code Generation** — A recursive DFS traversal of the tree assigns a binary code to each character (left = `0`, right = `1`).
4. **Bit-Level Packing** — The encoded bitstream is packed into actual bytes using bitwise shift and OR operations, rather than storing `'0'`/`'1'` as literal characters (which would not compress anything, since each character itself still occupies a full byte).
5. **Custom Binary Format** — The compressed file stores a self-contained header (original size, padding bit count, frequency table) followed by the packed data, so the file can be decompressed without any external information.
6. **Decompression** — The header is read to rebuild an identical Huffman tree (tree construction is deterministic given the same frequency table), the packed bytes are unpacked back into a bitstream, and the bitstream is walked through the tree to reconstruct the original bytes exactly.

## Build

```bash
g++ -std=c++17 -O2 -o huff huffman.cpp
```

## Usage

```bash
./huff compress <input_file> [output_file]
./huff decompress <compressed_file> [output_file]
```

Example:
```bash
./huff compress report.txt report.huf
./huff decompress report.huf report_restored.txt
```

## Benchmark Results

All results below were verified with byte-for-byte round-trip comparison (`diff`/`cmp`) between the original and decompressed files.

| Input | Original Size | Compressed Size | Change | Notes |
|---|---|---|---|---|
| Natural text, repetitive (sample paragraph ×200) | 23,600 bytes | 13,006 bytes | **−44.9%** | Best-case scenario — high redundancy |
| Short mixed text | 135 bytes | 241 bytes | +78% | Header overhead exceeds savings on small files |
| Single repeated character | 10 bytes | smaller | compresses | Edge case (one-symbol tree) handled explicitly |
| Empty file | 0 bytes | — | rejected gracefully | No crash; explicit empty-input check |
| High-byte / binary content | round-trip verified | — | lossless | Confirms correctness beyond plain ASCII |
| Random / high-entropy data | 5,000 bytes | 6,290 bytes | +25.8% | Expected — no statistical redundancy to exploit |

### Key observations

- **Compression effectiveness depends entirely on redundancy in the input.** Natural text has skewed character frequencies (e.g., spaces and common letters dominate), which Huffman coding exploits effectively.
- **Small files can grow after "compression."** The header (frequency table + metadata) has a fixed-ish cost; for small inputs, this overhead can exceed the savings from shorter codes. This is a known, expected tradeoff present in real-world compression formats as well.
- **Random/high-entropy data does not compress.** This matches the theoretical limit described by Shannon entropy — when byte values are close to uniformly distributed, there is no statistical redundancy left to exploit, and Huffman codes converge toward a fixed ~8 bits per symbol, while the header adds pure overhead. This is the same reason re-zipping an already-compressed file does not shrink it further.

## File Format

```
[originalSize: int][paddingBits: int][freqTableSize: int]
[ (symbol: char, count: int) × freqTableSize ]
[packedDataSize: int]
[packed bytes...]
```

## Possible Future Improvements

- Store frequency counts using a smaller integer type (e.g., `unsigned short`) to reduce header overhead on small files
- Encode the tree shape directly instead of the frequency table, for a more compact header
- Support adaptive/streaming compression for very large files without loading the entire input into memory

## What This Project Demonstrates

- Greedy algorithms and binary tree construction using a min-heap (priority queue)
- Recursive tree traversal (DFS) for code generation and decoding
- Low-level bit manipulation (bitwise shift/OR operations) for real, byte-level compression
- Binary file I/O and custom file format design
- Correctness verification through systematic edge-case testing (empty input, single-symbol input, binary/non-ASCII content, high-entropy data)
