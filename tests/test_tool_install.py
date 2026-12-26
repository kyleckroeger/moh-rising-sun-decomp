"""Shared build tools are replaced whole and only when they differ."""
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from setup import install


class ToolInstall(unittest.TestCase):
    def test_same_contents_are_left_alone(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "tool"
            install(b"one", path, 0o755)
            before = path.stat()
            install(b"one", path, 0o755)
            self.assertEqual((path.stat().st_ino, path.stat().st_mtime_ns), (before.st_ino, before.st_mtime_ns))

    def test_a_changed_tool_is_restored(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "tool"
            path.write_bytes(b"damaged")
            with path.open("rb") as running:
                install(b"good", path, 0o755)
                self.assertEqual(running.read(), b"damaged")
            self.assertEqual((path.read_bytes(), path.stat().st_mode & 0o777), (b"good", 0o755))
            self.assertEqual([p.name for p in Path(folder).iterdir()], ["tool"])


if __name__ == "__main__":
    unittest.main()
