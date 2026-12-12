"""Black-box checks of the installed CLI contract."""

import hashlib
import os
from pathlib import Path
import resource
import shutil
import signal
import subprocess
import tempfile
import unittest

from fixtures import JPEG, dated_photo

BINARY = Path(os.environ.get("OPTICHIVER", "./optichiver")).resolve()


class ArchiveTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.source = self.root / "input"
        self.source.mkdir()
        self.output = self.root / "output"
        self.disc = self.output / "disc0001"

    def invoke(self, *args, success=True, file_limit=None):
        def limit_writes():
            signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
            resource.setrlimit(resource.RLIMIT_FSIZE, (file_limit, file_limit))

        result = subprocess.run([BINARY, *args], cwd=self.root, capture_output=True,
                                text=True, timeout=10,
                                preexec_fn=limit_writes if file_limit else None)
        self.assertNotIn("Sanitizer", result.stderr)
        self.assertNotIn("runtime error:", result.stderr)
        if success:
            self.assertEqual(result.returncode, 0, result.stderr)
        else:
            self.assertGreater(result.returncode, 0, result.stdout)
            self.assertTrue(result.stderr)
            self.assertNotIn("Optichiver complete", result.stdout)
        return result

    def archive(self, *args, **kwargs):
        return self.invoke("--input", self.source, "--output", self.output, *args, **kwargs)

    def put(self, name, data):
        path = self.source / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        return path

    def payload(self):
        self.assertTrue(self.output.is_dir())
        return {str(p.relative_to(self.output)): p.read_bytes()
                for p in self.output.rglob("*") if p.is_file()}

    def test_help_and_validation(self):
        self.assertIn("--input", self.invoke("--help").stdout)
        self.invoke(success=False)
        self.invoke("--input", self.source, success=False)
        self.invoke("--input", "missing", "--output", self.output,
                    "--skipcheck", success=False)
        for args in [("--size", "bogus"), ("--size", "12"), ("--format", "YMM"),
                     ("--label", "../x"), ("--hash", "--checksum", "unknown"),
                     ("--hashfile", "x"), ("--bad-option",), ("extra",)]:
            with self.subTest(args=args):
                self.archive(*args, success=False)
        for size in ["-1", "0", "1.5", "10b", "18446744073709551616"]:
            with self.subTest(size=size):
                self.archive("--custom", "--size", size, success=False)
        self.assertFalse(self.output.exists())

    def test_exact_fit_across_directories_and_duplicates(self):
        self.put("b/photo.jpg", b"b" * 4)
        self.put("a/photo.jpg", b"a" * 6)
        self.put("c", b"c" * 6)
        self.put("d", b"")
        self.put("e", b"e" * 5)
        self.archive("--size", "10", "--custom")
        self.assertEqual(self.payload(), {
            "disc0001/a/photo.jpg": b"a" * 6,
            "disc0001/b/photo.jpg": b"b" * 4,
            "disc0002/c": b"c" * 6, "disc0002/d": b"",
            "disc0003/e": b"e" * 5,
        })

    def test_disc_labels_and_short_options(self):
        for i in range(100):
            self.put(f"{i:02}", b"x")
        self.invoke("-i", self.source, "-o", self.output, "-d", "trip",
                    "-k", "-b", "1", "-a", "-v")
        self.assertEqual(self.payload(),
                         {f"trip{i+1:04}/{i:02}": b"x" for i in range(100)})

    def test_reject_oversize_before_copying(self):
        self.put("a", b"ok")
        self.put("b", b"large")
        self.archive("--custom", "--size", "4", success=False)
        self.assertFalse(self.disc.exists())

    def test_large_custom_size_and_empty_tree(self):
        self.archive("--custom", "--size", "5000000000")
        self.assertEqual(self.payload(), {})
        self.put("empty", b"")
        self.archive("--size", "18446744073709551615", "--custom")
        self.assertEqual(self.payload(), {"disc0001/empty": b""})

    def test_literal_names_and_symlinks(self):
        name = "album name/John's \"photo\" $5 & 50%.jpg"
        path = self.put(name, b"title")
        self.put(".hidden", b"hidden")
        (self.source / "loop").symlink_to(self.source)
        (self.source / "alias").symlink_to(path)
        self.output = self.root / "new folder" / "my photos"
        self.archive()
        self.assertEqual(self.payload(), {"disc0001/" + name: b"title",
                                          "disc0001/.hidden": b"hidden"})

    def test_refuse_overwrite_and_overlap(self):
        original = self.put("important", b"original")
        self.output.mkdir()
        existing = self.output / "keep"
        existing.write_bytes(b"previous")
        self.archive(success=False)
        self.assertEqual(existing.read_bytes(), b"previous")
        existing.unlink()
        self.archive("--hash", "--hashfile", original, success=False)
        self.assertEqual(original.read_bytes(), b"original")
        self.invoke("-i", self.source, "-o", self.source, success=False)
        alias = self.root / "alias"
        alias.symlink_to(self.source)
        self.invoke("-i", self.source, "-o", alias / "archive", success=False)
        self.assertEqual(list(self.source.iterdir()), [original])

    def test_reserved_manifest_and_existing_hashfile(self):
        self.put("hashes.txt", b"source")
        self.archive("--hash", success=False)
        previous = self.root / "old.txt"
        previous.write_bytes(b"keep me")
        self.archive("--hash", "--hashfile", previous, "--format", "Y", success=False)
        self.assertEqual(previous.read_bytes(), b"keep me")

    def test_short_write_removes_partial_file_and_manifests(self):
        path = self.put("too_big", b"x" * 5000)
        manifest = self.root / "all.txt"
        self.archive("--hash", "--hashfile", manifest, success=False, file_limit=4096)
        self.assertTrue(self.disc.is_dir())
        self.assertEqual(self.payload(), {})
        self.assertFalse(manifest.exists())
        self.assertEqual(path.stat().st_size, 5000)
        self.output = self.root / "plain"
        self.archive(success=False, file_limit=4096)
        self.assertEqual(self.payload(), {})

    def test_manifest_flush_error_is_reported(self):
        for i in range(8):
            self.put(str(i), b"x")
        self.archive("--hash", success=False, file_limit=512)
        self.assertEqual(len(self.payload()), 8)
        self.assertFalse((self.disc / "hashes.txt").exists())

    def test_insufficient_space_before_copy(self):
        # A sparse input needs no data blocks. Limit writes even on regression.
        space = os.statvfs(self.root)
        size = (space.f_blocks + 1) * space.f_frsize
        try:
            with self.put("large", b"").open("wb") as stream:
                stream.truncate(size)
        except OSError:
            self.skipTest("Filesystem cannot create this sparse test file")
        result = self.archive("--custom", "--size", str(size), file_limit=4096,
                              success=False)
        self.assertIn("Not enough free space", result.stderr)
        self.assertFalse(self.disc.exists())

    def test_dates_and_missing_metadata(self):
        data = dated_photo()
        self.put("a.jpg", data)
        self.put("b.jpg", JPEG)
        self.put("c.jpg", dated_photo("2023:02:29 10:00:00"))
        self.put("d.txt", b"text")
        for fmt, prefix in [("Y", "2024"), ("YM", "2024/02"), ("YMD", "2024/02/29")]:
            with self.subTest(fmt=fmt):
                self.output = self.root / fmt
                self.archive("--format", fmt)
                self.assertEqual(self.payload(), {
                    f"disc0001/{prefix}/a.jpg": data,
                    "disc0001/NONE/b.jpg": JPEG,
                    "disc0001/NONE/c.jpg": dated_photo("2023:02:29 10:00:00"),
                    "disc0001/NONE/d.txt": b"text",
                })

    def test_manifests_match_each_disc_and_input(self):
        data = dated_photo() + bytes(range(256)) * 1200
        paths = [self.put(name, data + bytes([i]))
                 for i, name in enumerate(["a/first photo.jpg", "b/next.jpg"])]
        manifest = self.root / "all.txt"
        self.archive("--checksum", "sha256", "--hashfile", manifest, "--hash",
                     "--format", "YMD", "--custom", "--size", str(len(data) + 1))
        expected = []
        for i, path in enumerate(paths, 1):
            disc = self.output / f"disc{i:04}"
            rel = Path("2024/02/29") / path.relative_to(self.source)
            self.assertEqual((disc / rel).read_bytes(), path.read_bytes())
            digest = hashlib.sha256(path.read_bytes()).hexdigest()
            expected.append(f"{digest}  {path}")
            self.assertEqual(self.entries(disc / "hashes.txt"), [f"{digest}  {rel}"])
        self.assertEqual(self.entries(manifest), expected)

    @staticmethod
    def entries(path):
        return path.read_text().split("[hashes]\n", 1)[1].splitlines()

    def test_default_hash_escaping_and_readback(self):
        self.put("name\nwith\\slash", b"data")
        self.put("zero", b"")
        self.archive("--hash")
        lines = self.entries(self.disc / "hashes.txt")
        self.assertEqual(lines, [
            "\\" + hashlib.sha256(b"data").hexdigest() + "  name\\nwith\\\\slash",
            hashlib.sha256(b"").hexdigest() + "  zero",
        ])
        if shutil.which("sha256sum"):
            subprocess.run(["sha256sum", "--check", "--strict", "-"], cwd=self.disc,
                           input="\n".join(lines) + "\n", check=True, text=True,
                           stdout=subprocess.DEVNULL)

    def test_supported_checksums(self):
        self.put("file", b"data")
        for name in ["md5", "sha1", "ripemd160", "sha224", "sha256", "sha384",
                     "sha512", "blake2b512", "blake2s256"]:
            with self.subTest(name=name):
                self.output = self.root / name
                self.archive("--checksum", name, "--hash")
                algo = {"blake2b512": "blake2b", "blake2s256": "blake2s"}.get(name, name)
                digest = hashlib.new(algo, b"data").hexdigest()
                self.assertEqual(self.entries(self.output / "disc0001/hashes.txt"),
                                 [f"{digest}  file"])

    def test_input_manifest_only(self):
        path = self.put("file", b"data")
        target = self.root / "input.txt"
        self.invoke("--input", self.source, "--hash", "--hashfile", target)
        self.assertEqual(self.entries(target), [hashlib.sha256(b"data").hexdigest()
                                               + f"  {path}"])


if __name__ == "__main__":
    unittest.main()
