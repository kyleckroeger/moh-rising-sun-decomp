"""A stalled tool call is repeated; a failing one is not."""
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from tool_runner import run

COUNT = "echo x >> calls; "


class ToolRunner(unittest.TestCase):
    def calls(self, script, error=None):
        with tempfile.TemporaryDirectory() as folder:
            folder = Path(folder)
            args = ["sh", "-c", COUNT + script], folder, folder / "log"
            if error:
                with self.assertRaisesRegex(RuntimeError, error):
                    run(*args, limit=0.5)
            else:
                run(*args, limit=0.5)
            return len((folder / "calls").read_text().split())

    def test_success_runs_once(self):
        self.assertEqual(1, self.calls("true"))

    def test_error_is_not_repeated(self):
        self.assertEqual(1, self.calls("exit 3", "exited 3"))

    def test_stall_is_repeated(self):
        self.assertEqual(2, self.calls("[ $(wc -l < calls) = 2 ] || sleep 30"))

    def test_endless_stall_fails(self):
        self.assertEqual(3, self.calls("sleep 30", "timed out"))


if __name__ == "__main__":
    unittest.main()
