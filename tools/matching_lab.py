#!/usr/bin/env python3
"""Local search for reviewable source changes in registered comparisons.

Only writes diagnostics below scratch/. Never substitutes compiled output into
the game or records credit. Verify reviewed changes with the ordinary build.
"""

import argparse
import difflib
import hashlib
import itertools
import json
import math
import os
import re
import struct
import tempfile
import time
from collections import Counter, defaultdict
from pathlib import Path

from audit import load_target
from comparisons import (
    function_bytes,
    inspect_comparison,
    comparison_compilers,
    load_comparisons,
    validate_inventory,
)
from formats import Elf32
from progress_report import fingerprints
from project_build import compile_unit, validate_units
from native_assembly import source_ranges
from setup import ROOT
from tool_runner import sha256


def read(p):
    return json.loads(p.read_text())


def digest(item):
    return hashlib.sha256(json.dumps(item, sort_keys=True).encode()).hexdigest()


def words(text):
    return struct.unpack(f">{len(text) // 4}I", text)


def distance(a, b):
    """Unmodified linked PowerPC words. A shift is not a local substitution."""
    n = min(len(a), len(b))
    first = next((i for i in range(n) if a[i] != b[i]), n)
    changed = sum(x != y for x, y in zip(a, b)) + abs(len(a) - len(b))
    if a == b:
        kind = "identical"
    elif len(a) != len(b):
        kind = "length"
    elif Counter(a) == Counter(b):
        kind = "order"
    elif all((x >> 26) == (y >> 26) for x, y in zip(a, b)):
        kind = "operands"
    else:
        kind = "instructions"
    return {
        "kind": kind,
        "words": changed,
        "first": 4 * first if changed else None,
        "length_delta": 4 * (len(b) - len(a)),
    }


def rank(result):
    """Sort whole-unit results. A matching prefix cannot earn exact credit."""
    if "error" in result:
        return (1,)
    fs = result["functions"]
    return (
        0,
        -sum(f["size"] for f in fs if f["exact"]),
        sum(f["words"] + abs(f["length_delta"]) // 4 for f in fs),
        sum(f["differing_bytes"] for f in fs),
    )


def save(path, obj):
    path.parent.mkdir(exist_ok=True, parents=True)
    with tempfile.NamedTemporaryFile(mode="w", dir=path.parent, delete=False) as tmp:
        json.dump(obj, tmp, indent=2)
        tmp.write("\n")
    os.replace(tmp.name, path)


class Lab:
    def __init__(self):
        _, self.original = load_target()
        self.snap = read(ROOT / "progress/GR8E69.snapshot.json")
        self.target = hashlib.sha256(self.original.data).hexdigest()
        if self.target != self.snap["original_elf_sha256"]:
            raise ValueError("Wrong snapshot target")
        units = load_comparisons(ROOT)
        config = ROOT / "config/GR8E69"
        self.linked = {name: read(config / name) for name in read(config / "project.json")["units"]}
        validate_inventory(units, list(self.linked.values()))
        self.units = {u["id"]: u for u in units}
        self.root = ROOT / "scratch/matching"
        self.root.mkdir(parents=True, exist_ok=True)
        self.files = fingerprints(ROOT)
        self.profiles = {}
        compiler = ROOT / "build/compiler"
        self.compilers = {
            f"{family}/{version}": (compiler / family / version, compiler / "wibo")
            for family, version in comparison_compilers(units)
        }
        for v, (folder, runner) in self.compilers.items():
            self.profiles[v] = {
                p.name: sha256(p) for p in [runner, *sorted(folder.glob("*"))] if p.is_file()
            }
            expected = self.snap["comparisons"]["compiler_executables"][v]
            if any(self.profiles[v].get(name) != value for name, value in expected.items()):
                raise ValueError(f"Compiler differs from snapshot: {v}")
        if any("sda_externals" in u for u in self.units.values()):
            self.profiles["tools"] = {
                p.name: sha256(p) for p in (ROOT / "build/tools").glob("powerpc-eabi-*")
            }
        self.stamp = digest([self.target, self.files, self.profiles, sha256(Path(__file__))])
        self.cache = self.root / "cache" / self.stamp
        self.builds = 0
        self.hits = 0

    def evaluate(self, unit, source, fresh=False):
        key = digest([unit, source])
        path = self.cache / key[:2] / (key + ".json")
        if not fresh and path.exists():
            self.hits += 1
            cached = read(path)
            if cached.get("key") != key:
                raise ValueError("Cache key differs from source")
            return cached
        self.builds += 1
        started = time.monotonic()
        with tempfile.TemporaryDirectory(dir=self.root) as tmp:
            work = Path(tmp)
            src = work / "input" / Path(unit["source"]).name
            src.parent.mkdir()
            src.write_text(source)
            request = dict(unit, source=str(src.relative_to(ROOT)))
            try:
                compile_unit(
                    request, self.original, ROOT / "build/tools", self.compilers, work, comparison=True
                )
                obj = Elf32((work / "compiled.o").read_bytes())
                elf = Elf32((work / "compiled.elf").read_bytes())
                rows = inspect_comparison(self.original, obj, elf, unit)
                fs = []
                for row in rows:
                    if row["status"] == "linked_context":
                        continue
                    actual = dict(row, address=row["compiled_address"], size=row["compiled_size"])
                    a = words(function_bytes(self.original, row))
                    b = words(function_bytes(elf, actual))
                    fs.append(
                        dict(
                            distance(a, b),
                            name=row["name"],
                            address=row["address"],
                            actual=actual["address"],
                            size=row["size"],
                            differing_bytes=row["differing_bytes"],
                            exact=row["status"] == "exact_unlinked",
                            compiled_sha256=row["compiled_sha256"],
                        )
                    )
                result = {"functions": fs}
            except (ValueError, RuntimeError) as exc:
                if fresh or "timed out" in str(exc):
                    logs = [work / name for name in ("link.log", "assemble.log", "compile.log")]
                    log = next((p for p in logs if p.is_file()), None)
                    if log and isinstance(exc, RuntimeError):
                        detail = log.read_text(errors="replace")[-1200:]
                        raise RuntimeError(f"{unit['id']} {log.name} failed. {detail}") from exc
                    raise
                return {"error": str(exc).replace(str(work), "$work")}
            result.update(key=key, seconds=round(time.monotonic() - started, 4))
            save(path, result)
            return result


def select(lab, ids, addresses):
    chosen = {x if x.startswith("compare_") else "compare_" + x for x in ids}
    if addresses:
        targets = set(read(addresses))
        selected = {
            f["address"]: u["id"]
            for u in lab.units.values()
            for f in u["functions"]
            if f["address"] in targets and f["name"] in u["comparison_functions"]
        }
        if set(selected) != targets:
            raise ValueError(f"Unknown targets: {targets - set(selected)}")
        chosen.update(selected.values())
    if not chosen or chosen - lab.units.keys():
        raise ValueError("Specify at least one valid comparison unit or address list")
    return sorted(chosen)


def grams(ws, span=6):
    # Shape is for retrieving source examples only. The compiler and the
    # comparison verifier always see complete, unmodified instructions.
    def opcode(w):
        op = w >> 26
        if op in (19, 31):
            return op, (w >> 1) & 1023
        if op in (59, 63):
            return op, (w >> 1) & 31
        return op

    ops = [opcode(w) for w in ws]
    return set(zip(*(ops[i:] for i in range(span))))


def profile_key(unit):
    return (
        unit.get("compiler_family", "ProDG"),
        unit["compiler_version"],
        tuple(unit["compiler_flags"]),
        tuple(unit["include_dirs"]),
    )


class Examples:
    """Retrieve linked examples from the *current* source-pinned inventory."""

    def __init__(self, lab):
        self.lab = lab
        self.windows = defaultdict(list)
        self.examples = []
        self.externals = defaultdict(list)
        accepted = {u["id"]: u for u in lab.snap["units"]}

        def require(rel):
            if rel not in lab.files or lab.files[rel] != lab.snap["input_sha256"].get(rel):
                raise ValueError("Stale training input: " + rel)

        for k in lab.files.keys() | lab.snap["input_sha256"].keys():
            if k.startswith("include/"):
                require(k)
        require("config/GR8E69/project.json")
        for name, u in lab.linked.items():
            require("config/GR8E69/" + name)
            require(u["source"])
            record = accepted[u["id"]]
            if record["code_bytes"] != sum(f["size"] for f in source_ranges(u)):
                raise ValueError(u["id"])
            profile = profile_key(u)
            for f in u["functions"]:
                w = words(function_bytes(lab.original, f))
                gs = grams(w)
                i = len(self.examples)
                self.examples.append((u, f, profile))
                for g in gs:
                    self.windows[g].append(i)
                for ext in u.get("externals", {}):
                    self.externals[ext].append(i)
        self.total = len(self.examples)
        if self.total != lab.snap["progress"]["matching_functions"]:
            raise ValueError("Incomplete training inventory")

    def search(self, unit, f, offset, limit=6):
        """Find related blocks and unit-level dependencies under the same profile."""
        scores = Counter()
        profile = profile_key(unit)
        query = words(function_bytes(self.lab.original, f))
        at = (offset or 0) // 4
        for g in sorted(grams(query[max(0, at - 24) : at + 36]), key=repr):
            ids = self.windows.get(g, [])
            weight = math.log((self.total + 1) / (1 + len(ids)))
            for i in ids:
                scores[i] += weight
        for ext in unit["externals"]:
            ids = self.externals.get(ext, [])
            for i in ids:
                scores[i] += 2 * math.log((self.total + 1) / (1 + len(ids)))
        result, seen = [], {unit["source"]}
        for i, score in scores.most_common():
            u, func, other = self.examples[i]
            if u["source"] in seen or other != profile:
                continue
            seen.add(u["source"])
            result.append(
                {
                    "source": u["source"],
                    "function": func["name"],
                    "shared": sorted(unit["externals"].keys() & u["externals"].keys()),
                    "score": round(score, 2),
                }
            )
            if len(result) >= limit:
                break
        return result


# Small local proposals only. These patterns do not parse or establish C++ semantics.
ID = r"[A-Za-z_]\w*"
FIELD = ID + r"(?:(?:\.|->)" + ID + r"|\[\w+\])*"


def read_locals(source):
    """Materialize just the read of a member of an existing local."""
    for m in re.finditer(r"^( +)([A-Z]\w+) (\w+);\n", source, re.MULTILINE):
        indent, typ, var = m.groups()
        name = var + "View"
        if name in source:
            continue
        tail = source[m.end() :]
        pos = 0
        for line in tail.splitlines(keepends=True):
            if line.strip() and not line.startswith(indent):
                break
            if re.fullmatch(r" +\w+ = " + var + r"\.\w+;\n", line):
                alias = f"{indent}{typ} *{name} = &{var};\n"
                yield (
                    "read through pointer",
                    source[: m.end()]
                    + alias
                    + tail[:pos]
                    + line.replace(var + ".", name + "->")
                    + tail[pos + len(line) :],
                )
            pos += len(line)


def float_operands(source, fields):
    """Try local copies of explicitly selected float fields in arithmetic."""
    for m in re.finditer(r"^( +)" + FIELD + r" = ([^;{}]+);$", source, re.MULTILINE):
        if not re.search(r" [*/+-] ", m[2]) or "//" in m[0]:
            continue
        for member in re.finditer(r"(?<![\w.>])(" + FIELD + r")(?:->|\.)(\w+)(?![.\w(\[]|->)", m[2]):
            field = member[2]
            name = "initial" + field[0].upper() + field[1:]
            if field not in fields or name in source:
                continue
            decl = f"{m[1]}float {name} = {member[0]};\n"
            yield (
                "capture float",
                source[: m.start()]
                + decl
                + source[m.start() : m.start(2) + member.start()]
                + name
                + source[m.start(2) + member.end() :],
            )


def defer_initialization(source):
    for m in re.finditer(
        r"^( +)(?:const )?(?:int|bool|float) (\w+) = (?:\d+|true|false);\n", source, re.MULTILINE
    ):
        pos = m.end()
        for line in source[pos:].splitlines(keepends=True)[:4]:
            if not line.startswith(m[1]) or m[2] in line or not line.endswith(";\n") or "{" in line:
                break
            pos += len(line)
            yield (
                "defer initialization",
                source[: m.start()] + source[m.end() : pos] + m[0] + source[pos:],
            )


def inline_operand(source):
    """Single use in the next call, optionally after a local declaration. Parenthesize arithmetic."""
    pat = (
        r"^( +)(?:const )?(?:float|int) (\w+) = ("
        + FIELD
        + r"(?: [*/+-] "
        + FIELD
        + r")?|\d+\.\d+f / "
        + FIELD
        + r");\n"
    )
    for m in re.finditer(pat, source, re.MULTILINE):
        pos = m.end()
        local = re.match(m[1] + r"[A-Z]\w+ \w+;\n", source[pos:])
        if local:
            pos += local.end()
        line = source[pos:].partition("\n")[0]
        name = r"(?<![\w.>])" + m[2] + r"\b"
        if not line.startswith(m[1]) or not line.endswith(");") or len(re.findall(name, source)) != 2:
            continue
        if not re.search(r"[(,] *" + name + r"[,)]", line):
            continue
        new = re.sub(name, "(" + m[3] + ")", line)
        yield (
            "inline argument",
            source[: m.start()] + source[m.end() : pos] + new + source[pos + len(line) :],
        )


def pointer_entries(source):
    """Split an indexed pointer load into an entry address and its contents."""
    pattern = r"^( +)([\w:]+) \*(\w+) = ([^;{}\n]+)\[((?:1 \+ )?\w+)\];$"
    prev = None
    for m in re.finditer(pattern, source, re.MULTILINE):
        pad, typ, var, array, index = m.groups()
        alias = var + "Entry"
        if alias in source:
            continue
        # For a table with an initial pointer-sized slot, keep that offset
        # separate from the variable index (e.g. groups after a count).
        if index.startswith("1 + ") and array.startswith("((") and array.endswith(")"):
            addr, access = array[1:-1] + " + " + index[4:], alias + "[1]"
        else:
            addr, access = "&" + array + "[" + index + "]", "*" + alias
        text = f"{pad}{typ} **{alias} = {addr};\n{pad}{typ} *{var} = {access};"
        yield "pointer entry", source[: m.start()] + text + source[m.end() :]
        if prev and prev[1] + 1 == m.start() and prev[3] == pad:
            yield "paired pointer entries", source[: prev[0]] + prev[2] + "\n" + text + source[m.end() :]
        prev = m.start(), m.end(), text, pad


def proposals(source, kind, fields):
    cases = [
        pointer_entries(source),
        read_locals(source),
        float_operands(source, fields),
        inline_operand(source),
        defer_initialization(source),
    ]
    if kind == "order":
        cases.reverse()
    seen = set()
    for group in itertools.zip_longest(*cases):
        for edit in group:
            if edit and edit[1] not in seen:
                seen.add(edit[1])
                yield edit


def better(candidate, current):
    if "error" in candidate:
        return False
    preserve = {f["address"] for f in current["functions"] if f["exact"]}
    matched = {f["address"] for f in candidate["functions"] if f["exact"]}
    if {f["address"] for f in current["functions"]} != {f["address"] for f in candidate["functions"]}:
        return False
    return preserve <= matched and rank(candidate) < rank(current)


def investigate(lab, examples, unit, limit, fields):
    validate_units(lab.original, [unit])
    s = (ROOT / unit["source"]).read_text()
    seed = lab.evaluate(unit, s, fresh=True)
    targets = [f for f in seed["functions"] if not f["exact"]]
    hits = {f["address"]: examples.search(unit, f, f["first"], 3) for f in targets}
    best = seed
    changes = []
    rejected = 0
    edits = proposals(s, targets[0]["kind"], fields) if targets else []
    for label, new in itertools.islice(edits, limit):
        candidate = lab.evaluate(unit, new)
        rejected += int("error" in candidate)
        if not better(candidate, best):
            continue
        best = candidate
        patch = difflib.unified_diff(
            s.splitlines(True), new.splitlines(True), unit["source"], "candidate"
        )
        changes.append({"label": label, "diff": "".join(patch), "result": best})
        if all(f["exact"] for f in best["functions"]):
            break
    return {
        "source": unit["source"],
        "seed": seed,
        "examples": hits,
        "improvements": changes,
        "rejected": rejected,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("units", nargs="*")
    parser.add_argument("--addresses", type=Path, help="JSON array of hex target address strings")
    parser.add_argument(
        "--trials", type=int, default=0, help="Max scratch edits per comparison (default: inspect only)"
    )
    parser.add_argument(
        "--float-field", action="append", default=[], help="Member known to be float (repeatable)"
    )
    args = parser.parse_args()
    if args.trials < 0:
        parser.error("--trials must be nonnegative")
    lab = Lab()
    ids = select(lab, args.units, args.addresses)
    examples = Examples(lab)
    print(f"Indexed {examples.total} linked functions")
    results = {}
    for uid in ids:
        row = investigate(lab, examples, lab.units[uid], args.trials, args.float_field)
        results[uid] = row
        print(
            uid,
            [(f["kind"], f["words"]) for f in row["seed"]["functions"]],
            len(row["improvements"]),
            "improvements",
            flush=True,
        )
    if fingerprints(ROOT) != lab.files:
        raise ValueError("Inputs changed during search")
    report = lab.root / "reports" / lab.stamp / (digest([ids, args.trials, args.float_field]) + ".json")
    save(report, {"inputs": lab.stamp, "builds": lab.builds, "cache_hits": lab.hits, "results": results})
    print(f"{lab.builds} builds, {lab.hits} cache hits. Review only: {report.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
