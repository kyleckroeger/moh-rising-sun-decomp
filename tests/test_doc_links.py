"""Every relative link, and every source path named in the documentation, leads to a file. Needs no build."""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PAGES = [ROOT / "README.md", *sorted((ROOT / "docs").rglob("*.md"))]
LINK = re.compile(r"\[([^\]]*)\]\(<?([^)>\s]+)>?(?:\s+\"[^\"]*\")?\)")
CODE = re.compile(r"`+([^`]+)`+")
PATH = re.compile(r"(?:src|include|config|docs|tests|tools)/[\w./+*-]+")

# Paths in the repositories that a source was adapted from, not in this one.
UPSTREAM = {
    "src/dolphin/src/eth/eth.c", "src/dolphin/include/dolphin/eth/hashfunc.c",
    "src/ip/IPDhcp.c", "src/ip/IPEther.c", "src/os/OSFatal.c", "src/dvd/dvdFatal.c",
}


def anchors(text):
    """The names GitHub gives the headings of a page."""
    found, seen = set(), {}
    text = re.sub(r"^```.*?^```", "", text, flags=re.M | re.S)
    for heading in re.findall(r"^#{1,6}\s+(.+?)\s*#*$", text, re.M):
        name = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", heading).lower()
        name = re.sub(r"[^\w\- ]", "", name).replace(" ", "-")
        count = seen.get(name, 0)
        seen[name] = count + 1
        found.add(f"{name}-{count}" if count else name)
    return found


def broken_links(page, text):
    for _, target in LINK.findall(text):
        if re.match(r"[a-z][a-z0-9+.-]*:|//", target):
            continue
        name, _, anchor = target.partition("#")
        path = (page.parent / name).resolve() if name else page
        if not path.exists():
            yield target
        elif anchor and path.suffix == ".md" and anchor not in anchors(text if path == page else path.read_text()):
            yield target


def missing_paths(text):
    # A link's own text may name the path in another repository; its target is checked above.
    for code in CODE.findall(LINK.sub("", text)):
        if PATH.fullmatch(code) and code not in UPSTREAM:
            if not (any(ROOT.glob(code)) if "*" in code else (ROOT / code).exists()):
                yield code


class DocumentationLinks(unittest.TestCase):
    def test_relative_links_lead_to_files_and_headings(self):
        for page in PAGES:
            with self.subTest(page=str(page.relative_to(ROOT))):
                self.assertEqual(list(broken_links(page, page.read_text())), [])

    def test_named_paths_exist(self):
        for page in PAGES:
            with self.subTest(page=str(page.relative_to(ROOT))):
                self.assertEqual(list(missing_paths(page.read_text())), [])

    def test_the_checks_find_mistakes(self):
        page = ROOT / "docs/README.md"
        self.assertEqual(list(broken_links(page, "[a](../src/absent.c) [b](README.md#absent) [c](https://x.org/y)")),
                         ["../src/absent.c", "README.md#absent"])
        self.assertEqual(list(missing_paths("`src/absent.c` `src/absent/*.c` `src/crc.cpp` `src/ip/IPEther.c`")),
                         ["src/absent.c", "src/absent/*.c"])


if __name__ == "__main__":
    unittest.main()
