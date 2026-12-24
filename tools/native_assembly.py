"""Verify reviewed native assembly without inventing sized function symbols."""
import struct

from runtime_c import runtime_section
from sn_assembly import PC_STUBS, SN_UNITS, STARTUP, STARTUP_END, VECTOR_ZEROS, ZERO_START, ZERO_END

OUTER = "SkinGeneratePosAndNormalMatrices"
INNER = "SkinGenerateMatrices"
# Entry, address, length of the *section*, external definitions.
WINDOWS = {
    "eagl_skin_upload": (OUTER, 0x801eb800, 216,
                         {"skin_constants": "0x802d2e38", INNER: "0x801eb9ec"}),
    "eagl_skin_matrices": (INNER, 0x801eb9ec, 684, {}),
}


def assembly_section(unit):
    """Recognize only reviewed native assembler units, including in public CI."""
    key = unit.get("id")
    if key in SN_UNITS:
        return SN_UNITS[key][0](unit)
    if key not in WINDOWS:
        if any(k.startswith("assembly_") for k in unit) or unit.get("source", "").endswith(".s"):
            raise ValueError("Unreviewed assembly entry")
        return None
    name, start, length, externals = WINDOWS[key]
    section = dict(name=".text", address=hex(start), size=length)
    if unit != dict(id=key, source=f"src/eagl/{key}.s", category="reconstructed_game",
                    compiler_version="3.8.1", compiler_flags=[], include_dirs=[],
                    strip_unused=False, sections=[section], externals=externals,
                    assembly_entry=dict(name=name, address=hex(start), type=0, size=0, binding=1),
                    functions=[], discarded_functions=[], undefined_in_discarded_code=[]):
        raise ValueError("Invalid native assembly manifest")
    return section


def source_ranges(unit):
    """Return exclusive code owners. A section never becomes a function."""
    section = assembly_section(unit) or runtime_section(unit)
    if not section:
        return unit["functions"]
    embedded = {"sn_startup": ((ZERO_START, ZERO_END),), "sn_vectors": VECTOR_ZEROS}
    cursor = int(section["address"], 16)
    stop = cursor + section["size"]
    ranges = []
    for start, end in embedded.get(unit["id"], ()):
        ranges.append(dict(section, address=hex(cursor), size=start - cursor))
        cursor = end
    ranges.append(dict(section, address=hex(cursor), size=stop - cursor))
    return ranges


def assembly_ranges(units):
    """The two skin sections share a private calling convention. Link them together."""
    owners = [u for u in units if assembly_section(u)]
    skin = [u["id"] for u in owners if u["id"] in WINDOWS]
    if skin and sorted(skin) != sorted(WINDOWS):
        raise ValueError("Incomplete skin assembly pair")
    if len(owners) != len({u["id"] for u in owners}):
        raise ValueError("Duplicate assembly unit")
    return [s for u in owners for s in source_ranges(u)]


def check_entry(unit, symbols, text, address):
    labels = [unit["assembly_entry"], *unit.get("assembly_labels", [])]
    names = {s["name"] for s in labels}
    base = int(unit["sections"][0]["address"], 16)
    expected = [dict(s, section=text["index"], address=address + int(s["address"], 16) - base)
                for s in labels]
    # Nothing else may begin inside the window or extend into it. The input
    # object's section symbol is metadata, not another entry point.
    stop = address + unit["sections"][0]["size"]
    entries = [s for s in symbols if s["name"] in names or (
        s["section"] == text["index"] and s["type"] != 3 and s["address"] < stop
        and s["address"] + max(1, s["size"]) > address)]
    if sorted(entries, key=lambda s: s["name"]) != sorted(expected, key=lambda s: s["name"]):
        raise ValueError("Native assembly entry differs or overlaps another symbol")


def check_original(unit, symbols, sections):
    section = assembly_section(unit)
    [text] = [s for s in sections if s["name"] == section["name"]]
    address = int(section["address"], 16)
    check_entry(unit, symbols, text, address)
    functions = [s for s in symbols if s["section"] == text["index"] and s["type"] == 2 and s["size"]]
    if unit["id"] == "sn_startup":
        if text["address"] != STARTUP or not any(
                f["name"] == "__init_hardware" and f["address"] == STARTUP_END for f in functions):
            raise ValueError("Startup must fill the prefix of .init")
        return
    if unit["id"] in SN_UNITS:
        for name, addr in SN_UNITS[unit["id"]][2]:
            neighbor = dict(name=name, address=addr, size=0, type=0, binding=1, section=text["index"])
            if [s for s in symbols if s["name"] == name] != [neighbor]:
                raise ValueError("SN assembly boundary differs")
        return
    if (not any(f["address"] + f["size"] == address for f in functions)
            or not any(f["address"] == address + unit["sections"][0]["size"] for f in functions)):
        raise ValueError("Skin assembly must fill the gap between sized functions")


def check_native(unit, elf, text):
    section = assembly_section(unit)
    flags = 7 if section["name"] == ".init" else 6
    if text["size"] != section["size"] or text["flags"] != flags or text["type"] != 1:
        raise ValueError("Invalid native assembly text")
    symbols = list(elf.symbols())
    check_entry(unit, symbols, text, text["address"])
    if unit["id"] == "sn_eabi":
        # The only data dependency in the conversion is the 2^31 double.
        [split] = [s for s in elf.sections if s["name"] == ".rodata"]
        if (split["flags"] != 2 or split["type"] != 1 or split["size"] != 8
                or elf.contents(split) != struct.pack(">d", 2**31)):
            raise ValueError("Invalid SN EABI conversion constant")
    if elf.kind == 2:
        # ngcld defines the external names as absolute symbols in the script.
        resolved = [(s["name"], s["address"]) for s in symbols if s["binding"] and s["section"] == 0xfff1]
        if sorted(resolved) != sorted((n, int(a, 16)) for n, a in unit["externals"].items()):
            raise ValueError("Native assembly link dependencies differ")
        return

    if unit["id"] in SN_UNITS:
        expected = SN_UNITS[unit["id"]][1]()
    elif unit["assembly_entry"]["name"] == OUTER:
        expected = [(0x4a, 6, "skin_constants", 0), (0x4e, 4, "skin_constants", 0),
                    (0x58, 10, INNER, 0), (0x88, 11, ".text", 0x58)]
    else:
        expected = [(0x18, 11, ".text", 0x1c0)]
    actual = []
    for rel in elf.sections:
        if rel["type"] not in (4, 9):
            continue
        if (rel["type"] != 4 or rel["info"] != text["index"] or rel["entry_size"] != 12
                or rel["size"] % 12 or rel["link"] >= len(elf.sections)
                or elf.sections[rel["link"]]["type"] != 2):
            raise ValueError("Invalid native assembly relocations")
        for offset, info, addend in struct.iter_unpack(">IIi", elf.contents(rel)):
            if info >> 8 >= len(symbols):
                raise ValueError("Invalid native relocation symbol")
            symbol = symbols[info >> 8]
            if symbol["type"] == 3 and symbol["section"] == text["index"]:
                name = text["name"]
            elif (unit["id"] == "sn_eabi" and symbol["type"] == 3
                  and symbol["section"] == split["index"] and symbol["binding"] == 0
                  and symbol["address"] == 0):
                name = split["name"]
            elif (symbol["section"] == text["index"] and (
                    (unit["id"] == "sn_exi" and symbol["name"] == "SNHandler") or
                    (unit["id"] == "sn_fileserver" and symbol["name"] in PC_STUBS))):
                # check_entry already verified these labels in the input section.
                name = symbol["name"]
            elif symbol["section"] == 0 and symbol["binding"] == 1:
                name = symbol["name"]
            else:
                raise ValueError("Invalid native relocation target")
            actual.append((offset, info & 255, name, addend))
    if sorted(actual) != expected:
        raise ValueError("Native assembly relocations differ")
