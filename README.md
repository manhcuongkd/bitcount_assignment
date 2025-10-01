## BinaryCount

Efficient streaming counter for 0/1 transitions in massive files and streams. Designed for pipelines where data is uploaded to cloud storage while being analyzed.

### Build

Using CMake (C++17):

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The binary will be `build/binary_count` (or `build/Release/binary_count.exe` on Windows).

### Usage

```bash
binary_count [--input <path>|-i <path>|-] [--count-only|-c] [--buffer-size <bytes>] [--stat-interval <sec>]
```

- **--input, -i**: File path to read. Omit or use `-` to read from stdin.
- **--count-only, -c**: Do not pass-through input; only compute and print the transition count.
- **--buffer-size**: Read buffer size, accepts optional suffixes `K`, `M`, `G` (base 1024). Default: `8M`.
- **--stat-interval**: Print running stats to stderr every N seconds. Default: disabled.

The program treats any characters other than `0` and `1` as delimiters and ignores them for counting. It counts transitions whenever consecutive significant bits differ (0→1 or 1→0), even across buffer boundaries.

### Examples

- **Count transitions from a file**

```bash
binary_count -i huge.bin --count-only
```

- **Stream file to GCS while counting (pass-through)**

On Windows PowerShell:

```powershell
# Stream from file, count 0/1 transitions, forward bytes to gsutil
binary_count --input huge.bin --stat-interval 5 | gsutil cp - gs://my-bucket/path/huge.bin
```

`binary_count` writes progress and the final count to stderr, so it won't corrupt the stream to gsutil.

- **From stdin**

```bash
type huge.bin | binary_count | gsutil cp - gs://my-bucket/path/huge.bin
```

- **Just count with larger buffer and stats**

```bash
binary_count -i huge.bin -c --buffer-size 64M --stat-interval 2
```

### Notes

- Windows builds set stdin/stdout to binary mode to avoid newline translation.
- Large-file friendly; scanning is buffered and ignores non-binary characters.
- Performance tips: build with Release, increase `--buffer-size`, ensure fast storage.
