"""Time identical, single-disc archives and check the payload outside the timer."""

import argparse
from pathlib import Path
import statistics
import subprocess
import tempfile
import time

from fixtures import dated_photo


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binaries", nargs="+", type=Path)
    parser.add_argument("--files", default=250, type=int)
    parser.add_argument("--kib", default=64, type=int)
    parser.add_argument("--runs", default=5, type=int)
    parser.add_argument("--hash", action="store_true")
    parser.add_argument("--format", choices=("NONE", "YMD"), default="NONE")
    args = parser.parse_args()
    if min(args.files, args.kib, args.runs) < 1:
        parser.error("files, kib and runs must be positive")

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        source = root / "input"
        source.mkdir()
        photo = dated_photo().ljust(args.kib * 1024 - 8, b"\0")
        for i in range(args.files):
            (source / f"{i:06}.jpg").write_bytes(photo + i.to_bytes(8, "little"))

        times = {binary: [] for binary in args.binaries}
        for _ in range(args.runs):
            for binary, samples in times.items():
                with tempfile.TemporaryDirectory(dir=root) as work:
                    output = Path(work) / "out"
                    cmd = [binary.resolve(), "--input", source, "--output", output,
                           "--format", args.format]
                    if args.hash:
                        cmd.extend(["--hash", "--checksum", "sha256",
                                    "--hashfile", Path(work) / "all.txt"])
                    start = time.perf_counter()
                    subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
                    samples.append(time.perf_counter() - start)
                    folder = output / "disc0001"
                    if args.format == "YMD":
                        folder /= "2024/02/29"
                    for path in source.iterdir():
                        if path.read_bytes() != (folder / path.name).read_bytes():
                            raise ValueError(f"Content mismatch for {path}")

        print(f"{args.files} x {args.kib} KiB, {args.format}, "
              f"hash={args.hash}, {args.runs} runs")
        for binary, samples in times.items():
            median = statistics.median(samples)
            print(f"{binary}: median {median:.4f} s "
                  f"({args.files * args.kib / 1024 / median:.1f} MiB/s)")


if __name__ == "__main__":
    main()
