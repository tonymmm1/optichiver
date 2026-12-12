# Optichiver modernization

## Should this be Rust?

**Keep C for the current CLI.** The biggest gains came from removing process
launches, reducing file reads and fixing the packing algorithm. OpenSSL and
Exiv2 still handle the specialized work. A Rust port with the same I/O design
would need its own measurements. There is no Rust benchmark here.

Rust becomes more attractive if the project grows into a concurrent archive
manager with cancellation, retries and a persistent catalog. Ownership and
scoped cleanup would help manage file handles, buffers and shared state. A
port would still need a decision on EXIF library compatibility and tests for
disc accounting, archive layout and interrupted writes.

If that scope arrives, prototype a standalone Rust CLI against the same
fixtures first. Run `OPTICHIVER=/path/to/binary python3 tests/test_optichiver.py`
and the benchmarks below. Compare file paths, payload bytes, manifest entries,
peak memory and runtime on the same storage. Keep one implementation once
there is enough evidence to choose.

## What went wrong in 0.0.3

The baseline is commit `9b0b8ba`. These checks used disposable inputs.

| Observation | Cause | Change on this branch |
| --- | --- | --- |
| Two 6-byte files in different subdirectories both landed on `disc0002` with a 10-byte limit. | The sorter counted bytes repeatedly and reset counters on recursion. | Sort the inventory once and start a disc when the next file exceeds the remaining capacity. |
| Two `photo.jpg` files became one. A space in a name could leave no copy even with exit status zero. | Paths were flattened and passed through a shell. Child failures went unchecked. | Keep input-relative paths, create destinations exclusively and check direct I/O. |
| The output manifest included its own changing digest and lost nested path information. | A second traversal hashed everything in the output tree using basenames. | Write only successfully copied files to the current manifest, with paths relative to that disc. |
| Free space estimates were unrelated to the archive size. | Used blocks for the whole source filesystem were compared to free bytes. | Sum actual regular-file sizes and compare with available destination blocks. |
| The old test reported success with a missing helper and no output archive. | The harness treated a failed child as a successfully launched command. | Exercise the CLI in temporary directories and check exit status, paths, bytes, checksums and cleanup. |

Other changes include separate C17 compilation, checked 64-bit capacities,
order-independent flags, dynamically allocated paths and in-process EXIF
lookup. The scan keeps one directory open at a time. Its memory cost grows with
the number and length of input paths. The sorted inventory trades that memory
for repeatable disc assignments and checks before writing.

## Performance measurements

Local Linux x86-64, GCC 16.2 with `-O2`, OpenSSL 4.1.1, Exiv2 0.28.9 and
GExiv2 0.14.7. Times are median wall-clock milliseconds over five runs on XFS.
The two executables processed the same generated files on the same filesystem.
Each run used a fresh destination. The harness checked copied bytes after timing.

| Workload | 0.0.3 | C17 | Speedup |
| --- | ---: | ---: | ---: |
| 250 × 64 KiB, copy | 628.0 ms | 21.5 ms | 29.2× |
| 250 × 64 KiB, SHA-256 | 777.4 ms | 29.4 ms | 26.4× |
| 250 × 64 KiB, YMD and SHA-256 | 2,779.3 ms | 43.8 ms | 63.5× |
| 8 × 16 MiB, copy | 24.7 ms | 9.2 ms | 2.7× |
| 8 × 16 MiB, SHA-256 | 219.9 ms | 96.1 ms | 2.3× |

These measurements cover staging. The files are generated JPEGs padded to
size. The page cache is warm, writes are buffered and Linux may use filesystem
copy optimizations. Results on cold storage, real camera collections and
separate devices will differ. On tmpfs the YMD and SHA-256 workload took
2,619.3 ms versus 41.6 ms, and the large SHA-256 workload took 292.3 ms
versus 135.7 ms. No optical media were burned or timed.

The baseline spawned `cp` per file and `exiv2` per dated file. With both
manifests requested it also read the input for hashing and rehashed the output
separately. The new code streams 128 KiB chunks through one digest during copy.
Both manifests record that digest. Read-back verification is a separate step,
described in the [README](README.md#checksums-and-verification). Without hashing,
Linux can use `copy_file_range` with a buffered fallback. A buffered-only version
had been slower than the original for large copies on XFS.

### Reproduce the comparison

Run from the repository root. The baseline also needs the `exiv2` program and
`cp` on PATH. Choose a temporary directory on the filesystem of interest by
setting `TMPDIR`. Use a path without spaces for the baseline.

```sh
make clean && make
base=$(mktemp -d)
git archive 9b0b8ba | tar -x -C "$base"
make -C "$base"
python3 tests/benchmark.py "$base/optichiver" ./optichiver
python3 tests/benchmark.py "$base/optichiver" ./optichiver --hash
python3 tests/benchmark.py "$base/optichiver" ./optichiver --hash --format YMD
python3 tests/benchmark.py "$base/optichiver" ./optichiver --files 8 --kib 16384
python3 tests/benchmark.py "$base/optichiver" ./optichiver --files 8 --kib 16384 --hash
```

## Next improvements, in order

1. **Add independent verification and recovery.** A `--verify` mode could read
   back a mounted disc, list missing or mismatched files and return a nonzero
   status. Add a completion marker written only after a disc closes cleanly,
   then test interrupted runs and resumption. The current tool can leave earlier
   files on failure and does not provide an atomic snapshot.
2. **Plan for real media.** Add a dry run with payload, manifest bytes, file
   count and configurable reserved space per disc. Validate the presets with
   actual ISO or UDF images before promising that a full folder will fit.
3. **Measure real archives.** Include mixed JPEG, RAW and video files, separate
   source and destination devices, and a million-file tree. Track peak memory
   and time spent scanning, reading EXIF and copying. Try bounded concurrency
   only if those measurements show a benefit while retaining deterministic
   output and the same failure behavior.
