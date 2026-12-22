"""The two reviewed Gekko entry labels have no STT_FUNC records.

Keep section extent, symbol evidence and sized function counts independent.
These checks are specific to the two complete windows in docs/CodeMap.md.
"""
import struct

OUTER = "SkinGeneratePosAndNormalMatrices"
INNER = "SkinGenerateMatrices"
# Entry, address, length of the *section*, external definitions.
WINDOWS = {
    "eagl_skin_upload": (OUTER, 0x801eb800, 216,
                         {"skin_constants": "0x802d2e38", INNER: "0x801eb9ec"}),
    "eagl_skin_matrices": (INNER, 0x801eb9ec, 684, {}),
}


def assembly_section(unit):
    """Recognize only these two native assembler units, including in public CI."""
    key = unit.get("id")
    if key not in WINDOWS:
        if "assembly_entry" in unit or unit.get("source", "").endswith(".s"):
            raise ValueError("Unreviewed assembly entry")
        return None
    name, start, length, externals = WINDOWS[key]
    section = dict(name=".text", address=hex(start), size=length)
    if unit != dict(id=key, source=f"src/eagl/{key}.s", category="reconstructed_game",
                    compiler_version="3.8.1", compiler_flags=[], include_dirs=[],
                    strip_unused=False, sections=[section], externals=externals,
                    assembly_entry=dict(name=name, address=hex(start), type=0, size=0, binding=1),
                    functions=[], discarded_functions=[], undefined_in_discarded_code=[]):
        raise ValueError("Invalid skin assembly manifest")
    return section


def source_ranges(unit):
    """Return exclusive code owners. A section never becomes a function."""
    section = assembly_section(unit)
    return [section] if section else unit["functions"]


def assembly_ranges(units):
    """The two halves share a private calling convention. Link them together."""
    sections = [section for u in units if (section := assembly_section(u))]
    if sections and (len(sections) != len(WINDOWS) or len({s["address"] for s in sections}) != len(WINDOWS)):
        raise ValueError("Incomplete skin assembly pair")
    return sections


def check_entry(unit, symbols, text, address):
    name = unit["assembly_entry"]["name"]
    # Nothing else may begin inside the window or extend into it. The input
    # object's section symbol is metadata, not another entry point.
    stop = address + unit["sections"][0]["size"]
    entries = [s for s in symbols if s["name"] == name or (
        s["section"] == text["index"] and s["type"] != 3 and s["address"] < stop
        and s["address"] + max(1, s["size"]) > address)]
    if entries != [dict(unit["assembly_entry"], section=text["index"], address=address)]:
        raise ValueError("Skin assembly entry differs or overlaps another symbol")


def check_original(unit, symbols, sections):
    [text] = [s for s in sections if s["name"] == ".text"]
    address = int(unit["assembly_entry"]["address"], 16)
    check_entry(unit, symbols, text, address)
    functions = [s for s in symbols if s["section"] == text["index"] and s["type"] == 2 and s["size"]]
    if (not any(f["address"] + f["size"] == address for f in functions)
            or not any(f["address"] == address + unit["sections"][0]["size"] for f in functions)):
        raise ValueError("Skin assembly must fill the gap between sized functions")


def check_native(unit, elf, text):
    section = assembly_section(unit)
    if text["size"] != section["size"] or text["flags"] != 6 or text["type"] != 1:
        raise ValueError("Invalid skin assembly text")
    symbols = list(elf.symbols())
    check_entry(unit, symbols, text, text["address"])
    if elf.kind == 2:
        # ngcld defines the external names as absolute symbols in the script.
        resolved = [(s["name"], s["address"]) for s in symbols if s["binding"] and s["section"] == 0xfff1]
        if sorted(resolved) != sorted((n, int(a, 16)) for n, a in unit["externals"].items()):
            raise ValueError("Skin assembly link dependencies differ")
        return

    # Require ordinary HA/LO table references, a REL24 call, and the REL14
    # loop or alternate path. Absolute instructions are not a substitute.
    expected = ([(0x4a, 6, "skin_constants", 0), (0x4e, 4, "skin_constants", 0),
                 (0x58, 10, INNER, 0), (0x88, 11, ".text", 0x58)]
                if unit["assembly_entry"]["name"] == OUTER else [(0x18, 11, ".text", 0x1c0)])
    actual = []
    for rel in elf.sections:
        if rel["type"] not in (4, 9):
            continue
        if (rel["type"] != 4 or rel["info"] != text["index"] or rel["entry_size"] != 12
                or rel["size"] % 12 or rel["link"] >= len(elf.sections)
                or elf.sections[rel["link"]]["type"] != 2):
            raise ValueError("Invalid skin assembly relocations")
        for offset, info, addend in struct.iter_unpack(">IIi", elf.contents(rel)):
            if info >> 8 >= len(symbols):
                raise ValueError("Invalid skin relocation symbol")
            symbol = symbols[info >> 8]
            if symbol["type"] == 3 and symbol["section"] == text["index"]:
                name = ".text"
            elif symbol["section"] == 0 and symbol["binding"] == 1:
                name = symbol["name"]
            else:
                raise ValueError("Invalid skin relocation target")
            actual.append((offset, info & 255, name, addend))
    if sorted(actual) != expected:
        raise ValueError("Skin assembly relocations differ")
