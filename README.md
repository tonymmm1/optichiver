# Optichiver

Optichiver stages a directory of photos or other regular files into numbered,
size-limited folders for optical disc authoring. It can group photos by EXIF date
and write a checksum manifest for each disc. Burning and reading back the media
are separate steps.

## Build and test

Use a C17 compiler (GCC or Clang), Make, pkg-config, OpenSSL libcrypto, GLib
2.58+ and GExiv2 0.14. The tests use Python 3 and its standard library.
On Debian or Ubuntu the build and test commands are

```sh
sudo apt-get install build-essential pkg-config libssl-dev libgexiv2-dev python3
make
make test
make sanitize
```

On Fedora the packages are `make gcc pkgconf-pkg-config openssl-devel
libgexiv2-devel python3`. For the sanitizer build install the compiler's
AddressSanitizer and UndefinedBehaviorSanitizer runtimes. Use `make clean`
before changing compilers or build flags.

## Stage an archive

```sh
./optichiver --input ./photos --output ./stage --size BD --label trip \
  --format YMD --hash --hashfile ./source-hashes.txt --verbose
```

A photo named `photos/camera1/IMG_001.jpg` dated 2024-02-29 on the first disc
lands at `stage/trip0001/2024/02/29/camera1/IMG_001.jpg`. A second camera can
use the same filename without replacing it. The input tree should stay unchanged
throughout the run.

- The output directory must be new or empty and outside the input tree. A
  separate `--hashfile` must be a new file outside the input tree.
- Each regular file, including hidden and empty files, is processed in bytewise
  order of its input-relative path. Symlinks within the tree, special files and
  empty directories are skipped. File contents and relative paths are preserved.
  Ownership, permissions, timestamps and extended attributes are outside the
  archive format.
- Files stay together until the next file would exceed the disc's payload
  limit. Exact fits are allowed. An oversized file stops the run before copying.
  The output names default to `disc0001`, `disc0002`, etc.
- `--format NONE` (default) keeps the input-relative path directly on each disc.
  `Y`, `YM` and `YMD` add a date prefix using `Exif.Image.DateTime`. Files with
  missing, unreadable or invalid dates go under `NONE/` in those modes.
- The free space check compares total input bytes with available space at the
  destination. `--skipcheck` disables this estimate. Both the estimate and the
  disc limit exclude directory, filesystem and manifest overhead. Allow room
  for them when sizing your media.
- A failed run returns a nonzero status. Earlier copies can remain. Inspect the
  failure and retry with a fresh destination. Keep the originals until you have
  verified the archive.

| Preset | Payload limit in bytes |
| --- | ---: |
| DVD (default) | 4,700,000,000 |
| DVD-DL | 9,400,000,000 |
| BD | 25,000,000,000 |
| BD-DL | 50,000,000,000 |
| BD-QL | 100,000,000,000 |

These are the original program's presets. To set a limit in bytes, use
`--custom --size 4500000000`. Run `./optichiver --help` for all options.

## Checksums and verification

`--hash` writes `hashes.txt` with disc-relative paths and SHA-256 by default.
For the previous default, specify `--checksum md5`. With `--format NONE`, a
top-level input path named `hashes.txt` conflicts with the per-disc manifest
and the run stops. The optional `--hashfile` uses absolute source paths.
To inventory just the source files, omit the output directory.

```sh
./optichiver --input ./photos --hash --hashfile ./inventory.txt
```

Both manifests use the digest of the input bytes streamed during the copy.
**Read the destination back independently** to check the stored bytes. For
SHA-256, run the following from each staged or mounted disc root. The first
command removes the Optichiver header from the stream sent to GNU sha256sum.

```sh
sed '1,/^\[hashes\]$/d' hashes.txt | sha256sum --check --strict -
```

## Changes since 0.0.3

Nested paths now survive archiving, output must be fresh, and the default digest
has changed from MD5 to SHA-256. The build links GExiv2 directly. The external
`exiv2`, `cp`, ImageMagick and jhead commands are no longer needed.
[Modernization notes](MODERNIZATION.md) cover the measurements, design decisions,
Rust assessment and next improvements.
