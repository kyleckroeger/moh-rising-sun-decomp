"""Compile reviewed source units and check every byte of the complete image."""
import hashlib
import json
import os
import re
import shutil
import string
import struct
from pathlib import Path

from audit import load_target
from code_map import code_counts, sn_layout_groups
from formats import Elf32, verify_load_image
from initialized_data import data_units
from libgcc_gpr import shared_gpr_entries
from native_assembly import (assembly_ranges, assembly_section, check_native,
                           check_original, source_ranges)
from sn_assembly import SN_ALIGNMENT, check_alignment
from runtime_c import check_runtime_original, runtime_ranges, runtime_section
from tool_runner import run, sha256
from setup import ROOT, setup
from setup_compiler import setup_compiler
from sdk_build import (compile_sdk, sdk_link_script, resolve_external,
                       validate_string_fragment, place_string_fragment)


SHN_COMMON = 0xfff2


def allocated(elf):
    return [s for s in elf.sections if s["flags"] & 2 and s["size"]]


def function_records(elf):
    return sorted((s["name"], s["address"], s["size"], s["binding"])
                  for s in elf.symbols() if s["type"] == 2 and s["section"])


def manifest_functions(unit):
    return sorted((f["name"], int(f["address"], 16), f["size"], f["binding"])
                  for f in unit["functions"])


def compiled_functions(unit):
    """A compiler can emit a sized function for a reviewed unsized original label."""
    section = runtime_section(unit)
    if section:
        entry = unit["runtime_entry"]
        return [(entry["name"], int(entry["address"], 16), section["size"], entry["binding"])]
    return manifest_functions(unit)


def comparator_names(unit, names):
    """Compare SN's unnamed-namespace STL trees without changing either ELF.

    SN adds a compilation-specific six-character suffix to the input filename.
    Require one suffix for the whole compiler output and one for the original.
    Keep the entire enclosing type, filename, comparator and signature intact.
    """
    if unit.get("anonymous_comparator", False) is False:
        return names
    source = Path(unit["source"]).name
    if (unit["anonymous_comparator"] is not True
            or unit.get("compiler_family", "ProDG") != "ProDG"
            or unit["compiler_version"] != "3.8.1"
            or unit["category"] != "restored_library"
            or source not in ("source_Character_SkeletonData.cpp", "source_system_EAGLLoader.cpp")
            or unit["discarded_functions"] or unit["strip_unused"]
            or [s["name"] for s in unit["sections"]] != [".text"]):
        raise ValueError("Invalid anonymous comparator profile")
    prefix = "_GLOBAL_.N." + source
    pattern = re.compile(r"ZQ2" + str(len(prefix) + 6) + re.escape(prefix)
                         + r"([A-Za-z0-9]{6})7CompareZQ24_STL")

    def suffix(group):
        values = set()
        for name in group:
            match = pattern.search(name)
            if (not match or name.count("_GLOBAL_.N.") != 1
                    or not re.match(r"(_M_erase|_M_insert|insert_unique)__Q24_STLt8_Rb_tree5Z", name)):
                raise ValueError("Unexpected anonymous comparator type")
            values.add(match[1])
        if len(values) != 1:
            raise ValueError("Inconsistent anonymous namespace within one unit")
        return values.pop()

    target = suffix(f["name"] for f in unit["functions"])
    native = suffix(names)
    return [name.replace(prefix + native, prefix + target, 1) for name in names]


def namespace_token(unit):
    """The name SN gives a file's unnamed namespace: its path, then the compiler's process number.

    cc1plus writes the number in base 62, lowest digit first. "source_path" is the original path, which
    the unit is compiled from, and "compiler_process" the number the original names record.
    """
    path, process = unit.get("source_path"), unit.get("compiler_process")
    if path is None and process is None:
        return None
    if (not isinstance(path, str) or not re.fullmatch(r"(?:[A-Za-z0-9_]+/)*[A-Za-z0-9_]+\.cpp", path)
            or type(process) is not int or not 0 < process < 1 << 32 or unit.get("anonymous_comparator", False)
            or unit.get("compiler_family", "ProDG") != "ProDG" or Path(path).name != unit.get("original_file")
            or Path(path).name != Path(unit["source"]).name):
        raise ValueError("Invalid unnamed namespace record")
    digits = string.ascii_lowercase + string.ascii_uppercase + string.digits
    return "_GLOBAL_.N." + path.replace("/", "_"), "".join(digits[process // 62**i % 62] for i in range(6))


def record_process(unit, assembly):
    """Put the original compiler's process number in the names that hold this run's. No instruction or data changes."""
    prefix, suffix = namespace_token(unit)
    pattern = re.compile(re.escape(prefix) + "([A-Za-z0-9]{6})")
    if len(set(pattern.findall(assembly))) != 1:
        raise ValueError("Expected one unnamed namespace")
    if any(pattern.search(line) for line in assembly.splitlines() if re.match(r"\s*\.(ascii|asciz|string|byte)\b", line)):
        raise ValueError("Unnamed namespace appears in data")
    return pattern.sub(prefix + suffix, assembly)


def object_record(symbol):
    name = symbol["name"]
    # MW and SN append compilation-local sequence numbers to function statics.
    # SN also numbers compiler-generated dynamic-initialization guards.
    # Preserve each guard index; only its compilation-local final suffix varies.
    # Compare the stable name, binding, exact address and size instead.
    if symbol["binding"] == 0 and re.fullmatch(r"[A-Za-z_]\w*\$\d+", name):
        name = name.rsplit("$", 1)[0]
    if symbol["binding"] == 0 and re.fullmatch(r"(?:[A-Za-z_]\w*|_\.tmp_\d+)\.\d+", name):
        name = name.rsplit(".", 1)[0]
    return name, symbol["address"], symbol["size"], symbol["binding"]


def small_bss_guard(elf, section, unit):
    """Recover the extents of the labels in a native .sbss section that holds one SN guard.

    NgcAs 3.8.1 drops .size on labels of this section. This opt-in handles only one local initialization guard at its
    start, alone or followed by global objects, not arbitrary unsized labels. Each label extends to the next one.
    inspect_unit still requires independently sized original objects with the same identities.
    No native object or linked symbol is changed.
    """
    symbols = sorted((s for s in elf.symbols() if s['section'] == section['index']
                      and s['name'] and s['type'] != 3), key=lambda s: s['address'])
    if (unit.get('standalone_small_bss_guard') is not True
            or unit.get('compiler_family', 'ProDG') != 'ProDG'
            or unit.get('compiler_version') != '3.8.1'
            or section['name'] != '.sbss' or section['type'] != 8
            or section['flags'] != 3 or not section['size'] or section['size'] % 4
            or section['alignment'] != 4 or section['address'] % 4 or not symbols):
        raise ValueError('Invalid standalone small-BSS guard section')
    ends = [s['address'] for s in symbols[1:]] + [section['address'] + section['size']]
    sizes = [end - s['address'] for s, end in zip(symbols, ends)]
    if (symbols[0]['address'] != section['address'] or sizes[0] != 4
            or not re.fullmatch(r'_\.tmp_\d+\.\d+', symbols[0]['name'])
            or any(s['type'] != 0 or s['size'] not in (0, size) or size <= 0 or s['binding'] != (index > 0)
                   for index, (s, size) in enumerate(zip(symbols, sizes)))):
        raise ValueError('Invalid standalone small-BSS guard symbol')
    return [object_record(dict(s, size=size)) for s, size in zip(symbols, sizes)]


def code_section(unit):
    """Require one native code range. Startup code keeps its own section."""
    code = [s for s in unit["sections"] if s["name"] in (".text", ".init")]
    if len(code) != 1:
        raise ValueError("Expected one source code section")
    if (code[0]["name"] == ".init" and not assembly_section(unit) and
            (unit.get("compiler_family") != "GC" or unit["category"] != "restored_library" or len(unit["sections"]) != 1)):
        raise ValueError("Expected a standalone SDK startup fragment")
    return code[0]


def target_section(section, unit=None):
    """Permit read-only subsections, named native SN vtables and single weak functions, never BSS.

    A class with several bases has further vtables, named _vt.CLASS.BASE.
    A class in the unit's unnamed namespace has that namespace's recorded name in its own.
    """
    name = section["name"]
    token = namespace_token(unit) if unit else None
    plain = name.replace("".join(token), "", 1) if token else name
    target = section.get("target_name", name)
    readonly = target == ".rodata" and name.startswith(".rodata.")
    vtable = target == ".data" and re.fullmatch(r"\.gnu\.linkonce\.d\._vt\.[A-Za-z0-9_]+(?:\.[A-Za-z0-9_]+)?", plain)
    weak = target == ".text" and re.fullmatch(r"\.gnu\.linkonce\.t\.[A-Za-z0-9_.]+", name)
    if target != name and (not (readonly or vtable or weak) or section.get("type", 1) != 1):
        raise ValueError("Unsupported source section mapping")
    return target


def check_vtable_storage(elf, section, address, binding):
    """A linkonce mapping must own exactly one complete, named compiler vtable."""
    name = section["name"].removeprefix(".gnu.linkonce.d.")
    objects = [s for s in elf.symbols() if s["name"] == name and s["section"]]
    if (len(objects) != 1 or objects[0]["type"] != 1
            or objects[0]["address"] != address or objects[0]["size"] != section["size"]
            or objects[0]["binding"] not in binding):
        raise ValueError("Native vtable object ownership differs")
    overlapping = [s for s in elf.symbols() if s["size"] and s["type"] in (0, 1)
                   and s["section"] == objects[0]["section"]
                   and s["address"] < address + section["size"]
                   and address < s["address"] + s["size"]]
    if overlapping != objects:
        raise ValueError("Native vtable has overlapping object definitions")
    return objects[0]


def validate_shared_rodata(unit, section, by_id):
    """Fragments of one original file may emit the same complete literal pool."""
    owner_id = section["shared_from"]
    owner = by_id.get(owner_id) if isinstance(owner_id, str) else None
    keys = {"name", "address", "size", "shared_from"}
    if section["name"].startswith(".rodata."):
        keys.add("target_name")
    if (not owner or owner is unit or target_section(section) != ".rodata"
            or set(section) != keys
            or not unit.get("original_file") or unit.get("original_file_index") is None
            or unit.get("compiler_family", "ProDG") != "ProDG"
            or owner.get("compiler_family", "ProDG") != "ProDG"
            or any(unit.get(k) != owner.get(k) for k in (
                "original_file", "original_file_index", "category", "compiler_version",
                "compiler_flags", "include_dirs"))):
        raise ValueError("Invalid shared read-only pool or source scope")
    expected = {"name": ".rodata", "address": section["address"], "size": section["size"]}
    if section["name"].startswith(".rodata.") and any(
            s["name"] == section["name"] for s in owner["sections"]):
        expected = {k: v for k, v in section.items() if k != "shared_from"}
    if [s for s in owner["sections"] if s["name"] == expected["name"]] != [expected]:
        raise ValueError("Shared read-only pool needs one complete, independent owner")


def weak_functions(unit):
    """Inline functions emitted out of line: SN gives each its own section, and the linker gathers them elsewhere.

    A section entry named .gnu.linkonce.t.SYMBOL owns exactly the one function of that name.
    """
    prefix = ".gnu.linkonce.t."
    functions = {f["name"]: f for f in unit["functions"]}
    weak = {}
    for section in unit["sections"]:
        if not section["name"].startswith(prefix):
            continue
        func = functions.get(section["name"][len(prefix):])
        if (unit.get("compiler_family", "ProDG") != "ProDG" or unit.get("linkonce_destructor")
                or section.get("target_name") != ".text" or func is None or func["binding"] != 1
                or (func["address"], func["size"]) != (section["address"], section["size"])
                or func["name"] in unit["discarded_functions"]):
            raise ValueError("Weak code section must own its one function")
        weak[section["name"]] = func
    return weak


def common_storage(unit):
    """Static members without an initializer: SN emits commons, which the original linker placed itself."""
    commons = unit.get("commons", {})
    if "commons" in unit and (not isinstance(commons, dict) or not commons or
                              unit.get("compiler_family", "ProDG") != "ProDG" or
                              any(set(c) != {"address", "size"} or type(c["size"]) is not int or c["size"] <= 0
                                  for c in commons.values()) or
                              set(commons) & set(unit["externals"])):
        raise ValueError("Invalid common storage declaration")
    return {name: (int(c["address"], 16), c["size"]) for name, c in commons.items()}


def check_common_original(unit, symbols, sections):
    """Each common must be one complete global object of the original's zero-initialized storage."""
    for name, (address, size) in common_storage(unit).items():
        found = [s for s in symbols if s["name"] == name and s["section"]]
        if (len(found) != 1 or found[0]["type"] not in (0, 1) or found[0]["binding"] != 1
                or (found[0]["address"], found[0]["size"]) != (address, size)
                or sections[found[0]["section"]]["type"] != 8):
            raise ValueError(f"Common storage differs from the original object: {name}")


def weak_copies(unit):
    """Inline functions and vtables of shared headers that this object also emits, as weak linkonce sections.

    The original linker kept one copy, which another source owns. Name: section name.
    """
    names = unit.get("weak_copies", [])
    if "weak_copies" in unit and (not isinstance(names, list) or not names or len(set(names)) != len(names)
                                  or unit.get("compiler_family", "ProDG") != "ProDG"
                                  or set(names) & ({f["name"] for f in unit["functions"]}
                                                   | set(unit["discarded_functions"]) | set(unit["externals"]))):
        raise ValueError("Invalid weak copy declaration")
    return {n: f".gnu.linkonce.{'d' if n.startswith('_vt.') else 't'}.{n}" for n in names}


def original_copies(original, unit):
    """The kept copy of each weak definition: one complete global symbol in the target."""
    result = {}
    copies = weak_copies(unit)
    if not copies:
        return result
    for symbol in original.symbols():
        if symbol["name"] in copies and symbol["section"]:
            kind = 1 if symbol["name"].startswith("_vt.") else 2
            if symbol["name"] in result or symbol["type"] != kind or not symbol["binding"] or not symbol["size"]:
                raise ValueError(f"Weak copy lacks one original definition: {symbol['name']}")
            result[symbol["name"]] = symbol
    if set(result) != set(copies):
        raise ValueError(f"Weak copy is absent from the target: {sorted(set(copies) - set(result))}")
    return result


def literal_string(elf, address):
    """The printable, NUL-terminated string at this address of .rodata, with nothing named there."""
    section = next((s for s in elf.sections if s["name"] == ".rodata"
                    and s["address"] <= address < s["address"] + s["size"]), None)
    if section and not any(s["type"] == 1 and s["address"] <= address < s["address"] + s["size"] for s in elf.symbols()):
        text, end, _ = elf.contents(section)[address - section["address"]:].partition(b"\0")
        if text and end and all(32 <= c < 127 or c in b"\t\n\r" for c in text):
            return text
    raise ValueError(f"Weak copy refers to something other than a string literal: {address:#x}")


def check_weak_copies(unit, original, obj, linked):
    """Every word of a weak copy must equal the kept one's, except that each object's copy uses the float and
    string literals of its own pool: there the instruction and the literal's value must agree."""
    kept, symbols = original_copies(original, unit), list(obj.symbols())

    def read(elf, address, size):
        section = next(s for s in elf.sections if s["flags"] & 2 and s["type"] == 1
                       and s["address"] <= address < address + size <= s["address"] + s["size"])
        start = address - section["address"]
        return elf.contents(section)[start:start + size]

    for name, section_name in weak_copies(unit).items():
        address, size = kept[name]["address"], kept[name]["size"]
        ours, theirs = read(linked, address, size), read(original, address, size)
        index = next(s["index"] for s in obj.sections if s["name"] == section_name)
        relocations = []
        for section in obj.sections:
            if section["type"] == 4 and section["info"] == index:
                relocations += list(struct.iter_unpack(">IIi", obj.contents(section)))
        pool = {}  # Word offset: relocation type, for references to this object's own .rodata.
        for location, info, _ in relocations:
            target = symbols[info >> 8]["section"]
            if 0 < target < len(obj.sections) and obj.sections[target]["name"] == ".rodata":
                pool[location & ~3] = info & 255
        high = {}
        for offset in range(0, size, 4):
            mine, other = (struct.unpack_from(">I", data, offset)[0] for data in (ours, theirs))
            if offset not in pool:
                if mine != other:
                    raise ValueError(f"Weak copy differs from the original's: {unit['id']} {name}")
                continue
            if mine >> 16 != other >> 16 and pool[offset] != 6 or pool[offset] not in (4, 6):
                raise ValueError(f"Weak copy uses its literals differently: {unit['id']} {name}")
            if pool[offset] == 6:  # lis: R_PPC_ADDR16_HA
                if mine >> 16 != other >> 16 or mine >> 26 != 15 or mine >> 16 & 31:
                    raise ValueError(f"Weak copy uses its literals differently: {unit['id']} {name}")
                high[mine >> 21 & 31] = (mine << 16, other << 16)
                continue
            width = {48: 4, 50: 8, 14: None}.get(mine >> 26, 0)  # lfs, lfd, addi: R_PPC_ADDR16_LO
            base = high.get(mine >> 16 & 31)
            if width == 0 or not base:
                raise ValueError(f"Weak copy uses a literal that is neither float nor string: {unit['id']} {name}")
            low = [(value & 0xffff) - ((value & 0x8000) << 1) for value in (mine, other)]
            places = [(elf, (top + bottom) & 0xffffffff) for elf, top, bottom in zip((linked, original), base, low)]
            values = [read(elf, place, width) if width else literal_string(elf, place) for elf, place in places]
            if values[0] != values[1]:
                raise ValueError(f"Weak copy's literal differs from the original's: {unit['id']} {name}")


def dropped_destructor(unit):
    """The exit function that the linker removed from a file with global objects, or None.

    Compilers older than -fno-static-dtors list it in .dtors. The original's list is empty.
    """
    if "dropped_destructor" not in unit:
        return None
    name = unit["dropped_destructor"]
    if (not isinstance(name, str) or not name.startswith("_GLOBAL_.D.") or not unit["strip_unused"]
            or name not in unit["discarded_functions"] or unit.get("compiler_family", "ProDG") != "ProDG"
            or any(s["name"] == ".dtors" for s in unit["sections"])):
        raise ValueError("Invalid dropped destructor declaration")
    return name


def check_dropped_destructor(unit, obj):
    """Its .dtors section must be one pointer to it, and no other loaded section may refer to it."""
    name = dropped_destructor(unit)
    if name is None:
        return
    symbols = list(obj.symbols())
    lists = [s for s in allocated(obj) if s["name"] == ".dtors"]
    if len(lists) != 1 or (lists[0]["type"], lists[0]["size"]) != (1, 4) or any(obj.contents(lists[0])):
        raise ValueError("Expected one destructor list entry")
    users = []
    for section in obj.sections:
        if section["type"] == 4 and obj.sections[section["info"]]["flags"] & 2:
            for location, info, addend in struct.iter_unpack(">IIi", obj.contents(section)):
                symbol = symbols[info >> 8]
                target = symbol["name"]
                if symbol["type"] == 3:  # Through the section symbol: find the function at that place.
                    target = next((f["name"] for f in symbols if f["type"] == 2 and f["section"] == symbol["section"]
                                   and f["address"] <= addend < f["address"] + f["size"]), "")
                    whole = any(f["name"] == target and f["address"] == addend for f in symbols)
                else:
                    whole = addend == 0
                if section["info"] == lists[0]["index"] or target == name:
                    users.append((section["info"], location, info & 255, target, whole))
    if users != [(lists[0]["index"], 0, 1, name, True)]:  # R_PPC_ADDR32
        raise ValueError("Destructor list differs from its declaration")


def stripped_weak_functions(unit, obj):
    """Discarded functions that the compiler put in weak sections of their own: section name -> function.

    The original linker kept such a function only where something refers to it. validate_units has checked that the
    original has none of these; here, no code or data that stays may refer to one.
    """
    names = set(unit["discarded_functions"])
    symbols = list(obj.symbols())
    dropped = {}
    for section in allocated(obj):
        name = section["name"].removeprefix(".gnu.linkonce.t.")
        if name == section["name"] or name not in names:
            continue
        body = [(s["name"], s["type"], s["binding"], s["address"], s["size"]) for s in symbols
                if s["section"] == section["index"] and s["type"] != 3 and s["name"]]
        if (body != [(name, 2, 2, 0, section["size"])] or (section["type"], section["flags"]) != (1, 6)
                or not unit["strip_unused"] or unit.get("compiler_family", "ProDG") != "ProDG"):
            raise ValueError(f"Expected one complete stripped weak function in its own section: {name}")
        dropped[section["name"]] = section["index"]
    text = next((s["index"] for s in allocated(obj) if s["name"] == ".text"), None)
    unused = [f for f in symbols if f["type"] == 2 and f["section"] == text and f["name"] in names]
    for section in obj.sections:
        if section["type"] != 4 or not obj.sections[section["info"]]["flags"] & 2 or section["info"] in dropped.values():
            continue
        for location, info, _ in struct.iter_unpack(">IIi", obj.contents(section)):
            if symbols[info >> 8]["section"] in dropped.values() and not (section["info"] == text and any(
                    f["address"] <= location < f["address"] + f["size"] for f in unused)):
                raise ValueError(f"Retained code or data refers to a stripped weak function: {symbols[info >> 8]['name']}")
    return dropped


def check_only_dropped(obj, copy, dropped):
    """Every other loaded section, its relocations and all other function symbols must be unchanged."""
    gone = {n.removeprefix(".gnu.linkonce.t.") for n in dropped}

    def content(elf):
        symbols = list(elf.symbols())
        def place(symbol):
            section = elf.sections[symbol["section"]]["name"] if 0 < symbol["section"] < len(elf.sections) else symbol["section"]
            return section, "" if symbol["type"] == 3 else symbol["name"], symbol["address"], symbol["binding"]
        sections = {s["name"]: (s["type"], s["flags"], s["size"], s["type"] != 8 and elf.contents(s))
                    for s in allocated(elf) if s["name"] not in dropped}
        relocations = {elf.sections[s["info"]]["name"]: [(a, i & 255, place(symbols[i >> 8]), n)
                                                          for a, i, n in struct.iter_unpack(">IIi", elf.contents(s))]
                       for s in elf.sections if s["type"] == 4 and elf.sections[s["info"]]["flags"] & 2
                       and elf.sections[s["info"]]["name"] not in dropped}
        return sections, relocations, [f for f in function_records(elf) if f[0] not in gone]
    if (content(obj) != content(copy) or any(s["name"] in dropped for s in allocated(copy))
            or any(s["name"] in gone and s["section"] for s in copy.symbols())):
        raise ValueError("Dropping the unused sections changed the object")


def destructor_sections(unit):
    """SN emits implicit virtual destructors in weak, class-specific code sections."""
    enabled = unit.get("linkonce_destructor", False)
    if not isinstance(enabled, bool):
        raise ValueError("Invalid linkonce destructor option")
    if not enabled:
        return {}
    if (unit.get("compiler_family", "ProDG") != "ProDG" or "sda_externals" in unit
            or not unit["functions"] or not unit["strip_unused"]):
        raise ValueError("Expected native SN destructors with unused-code stripping")
    sections = {}
    for func in sorted(unit["functions"], key=lambda f: int(f["address"], 16)):
        name = func["name"]
        key = ".gnu.linkonce.t." + name
        if (not re.fullmatch(r"_\._[A-Za-z0-9_]+", name) or func["binding"] != 1
                or key in sections
                or not any(s["name"] == ".gnu.linkonce.d._vt." + name[3:]
                           and s.get("target_name") == ".data" for s in unit["sections"])):
            raise ValueError("Linkonce destructor requires its own class vtable")
        sections[key] = func
    return sections


def validate_units(original, units):
    """Pin ownership to original symbols and reject duplicate coverage."""
    symbols = list(original.symbols())
    original_functions = function_records(original)
    names = {s["name"] for s in symbols}
    intervals = []
    by_id = {u["id"]: u for u in units}
    if len(by_id) != len(units):
        raise ValueError("Duplicate unit identifier")
    for unit in units:
        destructor_sections(unit)
        name = dropped_destructor(unit)
        lists = [s for s in original.sections if s["name"] == ".dtors"]
        if name and (name in names or [s["size"] for s in lists] != [8]):
            raise ValueError("The original keeps a destructor list entry")
        comparator_names(unit, [f["name"] for f in unit["functions"]])
        token = namespace_token(unit)
        if token and not any("".join(token) in s["name"] for s in symbols):
            raise ValueError(f"The original has no such unnamed namespace: {unit['id']}")
        file_index = unit.get("original_file_index")
        if file_index is not None:
            if (not isinstance(file_index, int) or not 0 <= file_index < len(symbols)
                    or symbols[file_index]["type"] != 4
                    or symbols[file_index]["name"] != unit.get("original_file")):
                raise ValueError("Original source-file record differs")
        if unit["category"] not in ("reconstructed_game", "restored_library"):
            raise ValueError("Unknown source category")
        if "sdk_string_fragment" in unit:
            validate_string_fragment(unit, symbols, original.sections)
        guard = unit.get('standalone_small_bss_guard', False)
        if (not isinstance(guard, bool) or (guard and
                (not unit.get('original_file') or file_index is None
                 or len([s for s in unit['sections'] if s['name'] == '.sbss'
                         and s.get('type') == 8 and s['size'] % 4 == 0]) != 1))):
            raise ValueError('Standalone small-BSS guard requires scoped four-byte storage')
        retain_functions = unit.get("retain_function_symbols", False)
        if not isinstance(retain_functions, bool) or (retain_functions and not unit["strip_unused"]):
            raise ValueError("Function-symbol retention requires native unused-code stripping")
        if not set(unit.get("sda_externals", [])) <= set(unit["externals"]):
            raise ValueError("Small-data external lacks an original definition")
        local_externals = set(unit.get("local_externals", []))
        # The SN runtime references a neighboring file's local anchor. The
        # reviewed assembly manifest pins its scope and the relocation addend.
        cross_file = "local_external_files" in unit
        if cross_file and (not assembly_section(unit) or set(unit["local_external_files"]) != local_externals):
            raise ValueError("Unreviewed cross-file assembly anchor")
        if (not local_externals <= set(unit["externals"])
                or (local_externals and not unit.get("original_file") and not cross_file)):
            raise ValueError("Private external dependency scope is missing")
        if len({s["name"] for s in unit["sections"]}) != len(unit["sections"]):
            raise ValueError("Duplicate source section")
        text = code_section(unit)
        start, end = int(text["address"], 16), int(text["address"], 16) + text["size"]
        elsewhere = {f["name"] for f in weak_functions(unit).values()}
        functions = [f for f in manifest_functions(unit) if f[0] not in elsewhere]
        for f in manifest_functions(unit):
            if f[0] in elsewhere and [g for g in original_functions if f[1] < g[1] + g[2] and g[1] < f[1] + f[2]] != [f]:
                raise ValueError(f"Weak function differs from the original: {f[0]}")
        if sorted(functions + shared_gpr_entries(unit)) != [f for f in original_functions if start <= f[1] < end]:
            raise ValueError(f"Original function coverage differs: {unit['id']}")
        assembly = assembly_section(unit)
        if assembly:
            check_original(unit, symbols, original.sections)
        if runtime_section(unit):
            check_runtime_original(unit, symbols, original.sections)
        cursor = start
        for name, address, size, _ in sorted(compiled_functions(unit), key=lambda f: f[1]):
            if name in elsewhere:
                continue
            if address != cursor or size <= 0:
                raise ValueError("Code coverage has gaps or overlaps")
            cursor += size
        if cursor != end and not assembly:
            raise ValueError("Code coverage excludes part of a function")
        for section in unit["sections"]:
            address, size = int(section["address"], 16), section["size"]
            matches = [s for s in original.sections if s["name"] == target_section(section, unit) and
                       s["flags"] & 2 and s["type"] == section.get("type", 1) and size > 0 and
                       s["address"] <= address < address + size <= s["address"] + s["size"]]
            if len(matches) != 1:
                raise ValueError("Source section is outside the original section")
            if bool(matches[0]["flags"] & 4) != (section is text or target_section(section, unit) == ".text"):
                raise ValueError("Source code and data section kinds differ")
            if section["name"].startswith(".gnu.linkonce.d."):
                obj = check_vtable_storage(original, section, address, (1, 2))
                if obj["section"] != matches[0]["index"]:
                    raise ValueError("Native vtable belongs to another section")
            if "shared_from" in section:
                validate_shared_rodata(unit, section, by_id)
                if matches[0]["flags"] != 2 or matches[0]["type"] != 1:
                    raise ValueError("Shared pool must be initialized read-only data")
            else:
                intervals.append((address, address + size, unit["id"], section["name"]))
        check_common_original(unit, symbols, original.sections)
        for name, (address, size) in common_storage(unit).items():
            intervals.append((address, address + size, unit["id"], name))
        for name, copy in original_copies(original, unit).items():
            if any(b[2] == unit["id"] and b[0] < copy["address"] + copy["size"] and copy["address"] < b[1]
                   for b in intervals[-len(unit["sections"]) - len(common_storage(unit)):]):
                raise ValueError(f"Weak copy lies in this unit's own range: {name}")
        for name, address in unit["externals"].items():
            resolve_external(original, unit, name)
            if start <= int(address, 16) < end:
                raise ValueError(f"External is not an original definition: {name}")
        local_discards = set(unit.get("discarded_local_functions", []))
        if not local_discards <= set(unit["discarded_functions"]) or (local_discards and not unit.get("original_file")):
            raise ValueError("Discarded local function scope is missing")
        file_name, local_names = None, set()
        for symbol in symbols:
            if symbol["type"] == 4:
                file_name = symbol["name"]
            if file_name == unit.get("original_file") and symbol["binding"] == 0:
                local_names.add(symbol["name"])
        for name in unit["discarded_functions"] + unit["undefined_in_discarded_code"]:
            if name in names and (name not in local_discards or name in local_names):
                raise ValueError(f"Cannot discard a symbol present in the target: {name}")
    intervals.sort()
    for a, b in zip(intervals, intervals[1:]):
        if b[0] < a[1]:
            raise ValueError(f"Source ranges overlap: {a[2:]} and {b[2:]}")
    return intervals


def validate_object(obj, unit):
    if obj.kind != 1:
        raise ValueError("Expected a relocatable compiler object")
    symbols = list(obj.symbols())
    copies = weak_copies(unit)
    functions = [s for s in symbols if s["type"] == 2 and s["section"] and s["name"] not in copies]
    expected = {f[0] for f in compiled_functions(unit)} | set(unit["discarded_functions"])
    runtime = runtime_section(unit)
    if runtime and (function_records(obj) != [(unit["runtime_entry"]["name"], 0, runtime["size"], 1)]
                    or any(s["type"] in (4, 9) and s["size"] and
                           (s["info"] >= len(obj.sections) or obj.sections[s["info"]]["flags"] & 2)
                           for s in obj.sections)):
        raise ValueError("Unexpected runtime C object")
    entries = shared_gpr_entries(unit)
    if entries:
        records = sorted(manifest_functions(unit) + entries)
        address = int(unit["sections"][0]["address"], 16)
        expected_records = [(n, a - address, z, b) for n, a, z, b in records]
        if (function_records(obj) != expected_records or
                any(obj.sections[f["section"]]["name"] != ".text" for f in functions)):
            raise ValueError("Unexpected GCC register entry symbols")
        # Only the two outer functions own bytes. Every interior definition
        # has already been checked against its original suffix above.
        functions = [f for f in functions if f["name"] in expected]
    names = comparator_names(unit, [s["name"] for s in functions])
    if len(functions) != len(expected) or set(names) != expected:
        raise ValueError("Unexpected compiler function set")
    output = {s["name"]: s for s in allocated(obj)}
    for name, section_name in copies.items():
        section = output.get(section_name)
        defined = [s for s in symbols if s["section"] and section and s["section"] == section["index"] and s["name"]
                   and s["type"] != 3]
        if (not section or section["type"] != 1 or section["flags"] != (3 if name.startswith("_vt.") else 6)
                or [(s["name"], s["binding"], s["address"], s["size"]) for s in defined]
                != [(name, 2, 0, section["size"])]):
            raise ValueError(f"Expected one complete weak copy in its own section: {name}")
    expected_sections = {s["name"] for s in unit["sections"]} | set(copies.values())
    check_dropped_destructor(unit, obj)
    if dropped_destructor(unit):
        expected_sections.add(".dtors")
    stripped = stripped_weak_functions(unit, obj)
    expected_sections.update(stripped)
    weak = destructor_sections(unit)
    if weak:
        expected_sections.update(weak)
        if not unit["discarded_functions"]:
            expected_sections.remove(".text")
    if len(output) != len(allocated(obj)) or set(output) != expected_sections:
        raise ValueError("Unexpected allocated compiler output")
    if [name for name in output if name in weak] != list(weak):
        raise ValueError("Native destructor order differs from target")
    ordinary = [f for f in functions if f["section"] not in stripped.values()]
    for name, func in (weak | weak_functions(unit)).items():
        section = output[name]
        body = [f for f in functions if f["section"] == section["index"]]
        if (section["type"] != 1 or section["flags"] != 6 or section["address"] != 0
                or section["size"] != func["size"] or len(body) != 1
                or body[0]["name"] != func["name"] or body[0]["binding"] != 2
                or body[0]["address"] != 0 or body[0]["size"] != section["size"]
                or func["name"] in unit["discarded_functions"]):
            raise ValueError("Expected one complete weak function in its own section")
        ordinary = [f for f in ordinary if f["section"] != section["index"]]
    code_name = code_section(unit)["name"]
    text = output.get(code_name)
    code_flags = 7 if unit.get("id") == "sn_startup" else 6
    if text and (text["flags"] != code_flags or text["type"] != 1 or text["address"] != 0):
        raise ValueError("Unexpected compiler text")
    cursor = 0
    for f in sorted(ordinary, key=lambda s: s["address"]):
        if not text or f["section"] != text["index"] or f["address"] != cursor or f["size"] <= 0:
            raise ValueError("Unaccounted compiler code")
        cursor += f["size"]
    if assembly_section(unit):
        check_native(unit, obj, text)
    elif text and cursor != text["size"]:
        raise ValueError("Unaccounted compiler text bytes")
    for section in unit["sections"]:
        if weak and section["name"] == ".text":
            continue  # Only the complete destructors checked above are retained.
        actual = output[section["name"]]
        if actual["type"] != section.get("type", 1) or (section["name"] != code_name and actual["size"] != section["size"]):
            raise ValueError("Compiler data layout differs from manifest")
        if unit.get('standalone_small_bss_guard') and section['name'] == '.sbss':
            small_bss_guard(obj, actual, unit)
        if section["name"].startswith(".gnu.linkonce.d."):
            obj_symbol = check_vtable_storage(obj, section, 0, (2,))
            if actual["flags"] != 3 or obj_symbol["section"] != actual["index"]:
                raise ValueError("Native vtable compiler section differs")
    commons = {s["name"]: s["size"] for s in symbols if s["section"] == SHN_COMMON}
    if commons != {name: size for name, (_, size) in common_storage(unit).items()}:
        raise ValueError(f"Undeclared or missing common storage: {sorted(commons)}")
    absent = set(unit["undefined_in_discarded_code"])
    undefined = {s["name"] for s in symbols if s["binding"] and not s["section"] and s["name"]}
    if undefined != set(unit["externals"]) | absent:
        raise ValueError("Unexpected compiler dependencies")
    discarded = [s for s in functions if s["name"] in unit["discarded_functions"]]
    declared_local = set(unit.get("discarded_local_functions", []))
    if any(s["binding"] != 0 for s in discarded if s["name"] in declared_local):
        raise ValueError("Discarded function is not local to this input")
    small_externals = set()
    # SN retains unused declaration symbols in its executable symbol table.
    # Every relocation to an absent dependency must be in code being discarded.
    for section in obj.sections:
        if section["type"] == 9:
            raise ValueError("Unsupported implicit-addend relocation")
        if section["type"] != 4:
            continue
        if section["entry_size"] != 12 or section["size"] % 12:
            raise ValueError("Unexpected relocation format")
        if not obj.sections[section["info"]]["flags"] & 2:
            continue  # Debug references do not survive into the load image.
        for offset in range(0, section["size"], 12):
            location, info, _ = struct.unpack_from(">IIi", obj.contents(section), offset)
            symbol = symbols[info >> 8]
            if info & 255 == 109 and not symbol["section"]:
                small_externals.add(symbol["name"])
            if symbol["name"] in absent:
                if section["info"] not in stripped.values() and (not text or section["info"] != text["index"] or not any(
                        f["address"] <= location < f["address"] + f["size"] for f in discarded)):
                    raise ValueError("Retained code or data references an absent dependency")
    if small_externals != set(unit.get("sda_externals", [])):
        raise ValueError("Small-data external dependencies differ")


def inspect_unit(original, linked, unit):
    """Validate native layout/dependencies/storage; return all allocated output."""
    if linked.kind != 2:
        raise ValueError("Expected a linked source executable")
    actual_sections = allocated(linked)
    copies, kept = weak_copies(unit), original_copies(original, unit)
    by_name = {s["name"]: s for s in actual_sections}
    for name, section_name in copies.items():
        section = by_name.get(section_name)
        if not section or (section["address"], section["size"]) != (kept[name]["address"], kept[name]["size"]):
            raise ValueError(f"Weak copy is not linked at its original place: {unit['id']} {name}")
    actual_sections = [s for s in actual_sections if s["name"] not in copies.values()]
    expected = sorted((s["name"], int(s["address"], 16), s["size"]) for s in unit["sections"])
    if sorted((s["name"], s["address"], s["size"]) for s in actual_sections) != expected:
        raise ValueError("Linked source sections differ from manifest")
    if assembly_section(unit):
        check_native(unit, linked, actual_sections[0])
    records = [r for r in function_records(linked) if r[0] not in copies]
    names = comparator_names(unit, [record[0] for record in records])
    actual = sorted((name, *rec[1:]) for name, rec in zip(names, records))
    if actual != sorted(compiled_functions(unit) + shared_gpr_entries(unit)):
        raise ValueError("Linked source functions differ from original")
    if any(s["type"] in (4, 9) and s["size"] for s in linked.sections):
        raise ValueError("Linked source still has relocations")
    for name, (address, _) in common_storage(unit).items():
        if [s["address"] for s in linked.symbols() if s["name"] == name] != [address]:
            raise ValueError(f"Linked common storage differs: {name}")
    undefined_symbols = [s for s in linked.symbols() if s["binding"] and not s["section"] and s["name"]]
    # SN drops empty anchor sections but keeps their resolved symbol values.
    # Accept only the reviewed SDA externals, at their pinned original address.
    anchors = set(unit.get("sda_externals", []))
    for symbol in undefined_symbols:
        if symbol["name"] in anchors and (symbol["address"] != int(unit["externals"][symbol["name"]], 16)
                                           or symbol["size"] != 0 or symbol["type"] != 0):
            raise ValueError("Resolved small-data anchor differs")
    undefined = {s["name"] for s in undefined_symbols} - anchors
    if not undefined <= set(unit["undefined_in_discarded_code"]):
        raise ValueError("Unresolved linked source dependency")
    blobs = []
    for section in actual_sections:
        manifest_section = next(s for s in unit["sections"] if s["name"] == section["name"])
        target = next(s for s in original.sections if s["name"] == target_section(manifest_section, unit))
        if section["type"] != target["type"] or section["flags"] != target["flags"]:
            raise ValueError("Linked source section flags or type differ")
        if section["name"].startswith(".gnu.linkonce.d."):
            original_object = check_vtable_storage(original, manifest_section, section["address"], (1, 2))
            obj = check_vtable_storage(linked, manifest_section, section["address"], (original_object["binding"],))
            if obj["section"] != section["index"]:
                raise ValueError("Native vtable linked section differs")
        if section["type"] == 8:
            # Zeroes alone cannot verify BSS ownership. Require the original
            # named objects, sizes and addresses, scoped by source-file symbols.
            # SN .lcomm records retain a size but use STT_NOTYPE, including in
            # the original executable. Unsized labels do not establish storage,
            # except the explicitly checked standalone SN initialization guard.
            storage_types = (0, 1) if unit.get("compiler_family", "ProDG") == "ProDG" else (1,)
            original_objects, file_name, file_index = [], None, None
            for index, symbol in enumerate(original.symbols()):
                if symbol["type"] == 4:
                    file_name = symbol["name"]
                    file_index = index
                if symbol["type"] in storage_types and symbol["size"] and symbol["section"] == target["index"]:
                    if symbol["address"] < section["address"] + section["size"] and symbol["address"] + symbol["size"] > section["address"]:
                        if not section["address"] <= symbol["address"] < symbol["address"] + symbol["size"] <= section["address"] + section["size"]:
                            raise ValueError("BSS range excludes part of an original object")
                        if not symbol["binding"] and file_name != unit.get("original_file"):
                            raise ValueError("BSS range contains another source file's object")
                        if (not symbol["binding"] and "original_file_index" in unit
                                and file_index != unit["original_file_index"]):
                            raise ValueError("BSS range contains another source-file record's object")
                        original_objects.append(object_record(symbol))
            actual_objects = [object_record(s)
                              for s in linked.symbols() if s["type"] in storage_types and s["size"]
                              and s["section"] == section["index"]]
            if unit.get('standalone_small_bss_guard') and section['name'] == '.sbss':
                actual_objects = small_bss_guard(linked, section, unit)
            if not original_objects or sorted(actual_objects) != sorted(original_objects):
                raise ValueError(f"BSS object ownership differs: {unit['id']} {section['name']}")
        data = linked.contents(section) if section["type"] != 8 else None
        blobs.append(dict(unit=unit["id"], section=target["name"], source_section=section["name"], address=section["address"],
                          size=section["size"], type=section["type"], data=data, category=unit["category"]))
    return blobs


def verify_unit(original, linked, unit):
    """Exact acceptance always compares every allocated byte, including data."""
    blobs = inspect_unit(original, linked, unit)
    for blob in blobs:
        target = next(s for s in original.sections if s["name"] == blob["section"])
        offset = blob["address"] - target["address"]
        if blob["data"] is not None and blob["data"] != original.contents(target)[offset:offset + blob["size"]]:
            raise ValueError(f"Compiled source bytes differ: {unit['id']} {blob['source_section']}")
    return blobs


def write_context(original_path, original, blobs, directory):
    """Include each source blob once and omit its entire original interval."""
    layout = {"original": [], "alignment": []}
    assembly = []
    script = [f"ENTRY(__start)\n__start = {original.entry:#x};\nSECTIONS {{"]
    assertions = []
    for section in original.sections:
        if not section["flags"] & 2:
            continue
        name = section["name"]
        flags = "a" + ("w" if section["flags"] & 1 else "") + ("x" if section["flags"] & 4 else "")
        if section["type"] not in (1, 8):
            raise ValueError("Unsupported original section type")
        nobits = section["type"] == 8
        kind = "nobits" if nobits else "progbits"

        def original_fragment(label, address, size):
            if section["flags"] & 4 and size:
                layout["original"].append(dict(section=name, address=address, size=size))
            body = f'.space {size}' if nobits else (
                f'.incbin "{original_path}",{section["offset"] + address - section["address"]},{size}')
            assembly.append(f'.section {label},"{flags}",@{kind}\n{body}')
            script.append(f'KEEP(*({label}))')

        fragments = sorted((b for b in blobs if b["section"] == name), key=lambda b: b["address"])
        cursor = section["address"]
        script.append(f'{name} {cursor:#x} {"(NOLOAD) " if nobits else ""}: {{')
        for index, blob in enumerate(fragments):
            if blob["address"] < cursor or blob["address"] + blob["size"] > section["address"] + section["size"]:
                raise ValueError("Invalid source context interval")
            if name == ".text" and blob["unit"] in SN_ALIGNMENT:
                previous, start, end = SN_ALIGNMENT[blob["unit"]]
                if (not index or fragments[index - 1]["unit"] != previous or
                        cursor != start or blob["address"] != end):
                    raise ValueError("SN alignment boundaries differ")
                check_alignment(original, start, end)
                # The source-start assertion below checks the result of ALIGN.
                script.append("FILL(0x00) . = ALIGN(16);")
                layout["alignment"].append(dict(section=name, address=start, size=end - start))
            elif blob["address"] > cursor:
                label = f'.orig{name}_{index}'
                original_fragment(label, cursor, blob["address"] - cursor)
            source_name = blob.get("source_section", name)
            label = f'.source.{blob["unit"]}{source_name}'
            begin = f'__source_{blob["unit"]}_{source_name[1:]}_start'
            finish = f'__source_{blob["unit"]}_{source_name[1:]}_end'
            if blob.get("type", 1) != section["type"]:
                raise ValueError("Source context section type differs")
            body = f'.space {blob["size"]}' if nobits else f'.incbin "{blob["path"]}"'
            assembly.append(f'.section {label},"{flags}",@{kind}\n{body}')
            script.append(f'{begin} = .; *({label}) {finish} = .;')
            cursor = blob["address"] + blob["size"]
            assertions.extend([f'ASSERT({begin} == {blob["address"]:#x}, "Source start moved")',
                               f'ASSERT({finish} == {cursor:#x}, "Source end moved")'])
        if cursor < section["address"] + section["size"]:
            label = f'.orig{name}_tail'
            original_fragment(label, cursor, section["address"] + section["size"] - cursor)
        if not section["size"]:
            original_fragment(f'.orig{name}_empty', cursor, 0)
        script.append('}')
    (directory / "context.s").write_text("\n".join(assembly) + "\n")
    (directory / "context.ld").write_text("\n".join(script + ["}"] + assertions) + "\n")
    return layout


def progress(original, units, project):
    sections = {s["name"]: s["size"] for s in original.sections if s["flags"] & 6 == 6}
    if sections != project["progress"]["executable_sections"]:
        raise ValueError("Progress denominator differs from the original executable")
    validate_units(original, units)
    counts = code_counts(project["progress"], sn_layout_groups({u["id"] for u in units}))
    total = counts["total_executable_code_bytes"]
    assembly_bytes = sum(s["size"] for s in assembly_ranges(units))
    categories = {category: sum(f["size"] for u in units if u["category"] == category for f in source_ranges(u))
                  for category in ("reconstructed_game", "restored_library")}
    matched = sum(categories.values())
    if matched > total:
        raise ValueError("Matching instructions exceed code size")
    return dict(matching_code_bytes=matched, **counts,
                percent=100 * matched / total, categories=categories,
                unsized_assembly_bytes=assembly_bytes,
                unsized_c_bytes=sum(s["size"] for s in runtime_ranges(units)),
                matching_functions=sum(len(u["functions"]) for u in units))


def include_flags(unit, work):
    """Include folders relative to the work folder, so that the command is the same wherever the project lies.

    SN's preprocessor can write nothing and still report success, depending on the length of its command line.
    With absolute paths, a source that builds in one folder fails in another.
    """
    root = Path(os.path.relpath(ROOT, work)).as_posix()
    return [f"-I{root}/{path}" for path in unit["include_dirs"]]


def compile_unit(unit, original, tools, compilers, work, *, comparison=False):
    """Compile and natively link complete output; never patch generated bytes.

    The one edit to compiler output is record_process, on symbol names.
    """
    family = unit.get("compiler_family", "ProDG")
    compiler, wrapper = compilers[f"{family}/{unit['compiler_version']}"]
    linker, _ = compilers["ProDG/3.8.1"]
    env = os.environ.copy()
    env["SN_NGC_PATH"] = "Z:" + str(compiler).replace("/", "\\")
    source = ROOT / unit["source"]
    token = namespace_token(unit)
    compiled_source = unit["source_path"] if token else source.name
    (work / compiled_source).parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, work / compiled_source)

    def execute(stage, *args):
        run(args, work, work / f"{stage}.log", env)

    if family == "GC":
        compile_sdk(unit, compiler, wrapper, work, execute, comparison=comparison)
    elif family == "ProDG":
        if assembly_section(unit):
            if comparison:
                raise ValueError("Native assembly requires the complete verified build")
            assembly = source.name
        else:
            execute("compile", wrapper, compiler / "ngccc.exe", "-v", *unit["compiler_flags"], *(["-DDECOMP_COMPARE"] if comparison else []),
                    *include_flags(unit, work),
                    *(["-x", "assembler-with-cpp", "-E"] if shared_gpr_entries(unit) else ["-S"]),
                    compiled_source, "-o", "compiled.s")
            text = (work / "compiled.s").read_text(encoding="latin-1")
            if not re.search(r"^\s*\.(section|text|data|globl)\b", text, re.M):
                raise RuntimeError(f"The compiler wrote no code but reported success; see {work / 'compile.log'}")
            if token:
                (work / "compiled.s").write_text(record_process(unit, text), encoding="latin-1")
            assembly = "compiled.s"
        assembler = next(p for p in compiler.iterdir() if p.name.lower() == "ngcas.exe")
        execute("assemble", wrapper, assembler, assembly, "-o", "compiled.o")
    else:
        raise ValueError("Unsupported compiler family")
    obj = Elf32((work / "compiled.o").read_bytes())
    validate_object(obj, unit)
    linked_object = "compiled.o"
    dropped = ([".dtors"] if dropped_destructor(unit) else []) + (
        list(stripped_weak_functions(unit, obj)) if family == "ProDG" else [])
    if dropped:
        # SN's linker cannot discard a section, and a .dtors entry would keep the exit function.
        linked_object = "without-unused.o"
        execute("drop-unused", tools / "powerpc-eabi-objcopy", *(f"--remove-section={prefix}{name}" for name in dropped
                                                                 for prefix in ("", ".rela")), "compiled.o", linked_object)
        check_only_dropped(obj, Elf32((work / linked_object).read_bytes()), dropped)
    if "sdk_string_fragment" in unit:
        obj = place_string_fragment(unit, obj, tools, work, execute)
        validate_object(obj, unit)
    use_small_data = family == "GC" or "sda_externals" in unit
    if use_small_data:
        extra = {weak_copies(unit)[n]: c["address"] for n, c in original_copies(original, unit).items()}
        script = sdk_link_script(unit, obj, original, tools, work, execute, linked_object, extra,
                                 {n: a for n, (a, _) in common_storage(unit).items()})
    else:
        weak = destructor_sections(unit)
        script = "SECTIONS {\n"
        for section in unit["sections"]:
            name = section["name"]
            inputs = f"*({name})"
            if weak and name == ".text":
                inputs = " ".join(f"*({section})" for section in weak) + " *(.text)"
            script += f"{name} {section['address']} : {{ {inputs} }}\n"
        for name, copy in original_copies(original, unit).items():
            section = weak_copies(unit)[name]
            script += f"{section} {copy['address']:#x} : {{ *({section}) }}\n"
        script += "".join(f"{name} = {address:#x};\n" for name, (address, _) in common_storage(unit).items())
        script += "".join(f"{name} = {address};\n" for name, address in unit["externals"].items()) + "}\n"
    (work / "source.ld").write_text(script)
    strip_args = ["--strip-unused"] + [arg for f in unit["functions"] if f["binding"]
                                        for arg in ("--undefined", f["name"])] if unit["strip_unused"] else []
    if strip_args:
        strip_args += [arg for name in weak_copies(unit) for arg in ("--undefined", name)]
    if unit.get("retain_function_symbols", False):
        # Preserve local entry points and their verification symbols without
        # creating unresolved global symbols through --undefined.
        (work / "functions.keep").write_text("".join(f["name"] + "\n" for f in unit["functions"]))
        strip_args += ["--retain-symbols-file", "functions.keep"]
    execute("link", wrapper, linker / "ngcld.exe", *strip_args,
            *(["--fix-sda"] if use_small_data else []), "-T", "source.ld",
            "-o", "compiled.elf", *([] if use_small_data else [linked_object]))
    if weak_copies(unit):
        check_weak_copies(unit, original, obj, Elf32((work / "compiled.elf").read_bytes()))


def section_file(name):
    """A file name for one section's bytes. Weak functions of templates can have longer names than a file may."""
    plain = name[1:] + ".bin"
    return plain if len(plain) <= 200 else hashlib.sha256(name.encode()).hexdigest() + ".bin"


def build_project():
    directory = ROOT / "build/reconstruction"
    if directory.exists():
        shutil.rmtree(directory)
    directory.mkdir(parents=True)
    original_path, original = load_target()
    project_path = ROOT / "config/GR8E69/project.json"
    project = json.loads(project_path.read_text())
    units = [json.loads((project_path.parent / name).read_text()) for name in project["units"]]
    validate_units(original, units)
    assembly_ranges(units)
    tools = setup()
    compiler_keys = {(u.get("compiler_family", "ProDG"), u["compiler_version"]) for u in units}
    compiler_keys.add(("ProDG", "3.8.1"))
    compilers = {f"{family}/{version}": setup_compiler(version, family) for family, version in sorted(compiler_keys)}
    blobs, reports = [], []
    for unit in units:
        work = directory / "units" / unit["id"]
        work.mkdir(parents=True)
        family = unit.get("compiler_family", "ProDG")
        compile_unit(unit, original, tools, compilers, work)
        generated = verify_unit(original, Elf32((work / "compiled.elf").read_bytes()), unit)
        for blob in generated:
            # Every native copy has passed the byte comparison above. Emit the
            # verified owner's copy only once in the complete image and totals.
            if any(s["name"] == blob["source_section"] and "shared_from" in s
                   for s in unit["sections"]):
                continue
            data = blob.pop("data")
            if data is not None:
                blob["path"] = str(work / section_file(blob["source_section"]))
                Path(blob["path"]).write_bytes(data)
            blobs.append(blob)
        reports.append(dict(id=unit["id"], category=unit["category"],
                            functions=len(unit["functions"]), code_bytes=sum(f["size"] for f in source_ranges(unit)),
                            compiler_family=family, compiler_version=unit["compiler_version"], compiler_flags=unit["compiler_flags"],
                            strip_unused=unit["strip_unused"], discarded_functions=unit["discarded_functions"],
                            object_sha256=sha256(work / "compiled.o"),
                            linked_sha256=sha256(work / "compiled.elf")))
        print(f"Verified {unit['id']}: {reports[-1]['code_bytes']} code bytes", flush=True)
    # Standalone data does not create code units or contribute function bytes.
    receipts, data = data_units(ROOT, original, units, directory, tools)
    blobs.extend(data)
    layout = write_context(original_path, original, blobs, directory)
    for stage, args in [
        ("context-assemble", [tools / "powerpc-eabi-as", "context.s", "-o", "context.o"]),
        ("context-link", [tools / "powerpc-eabi-ld", "-T", "context.ld", "-o", "rebuilt.elf", "context.o"]),
        ("convert", [tools / "dtk", "elf2dol", "rebuilt.elf", "rebuilt.dol"]),
        ("reference", [tools / "dtk", "elf2dol", original_path, "reference.dol"]),
    ]:
        run(args, directory, directory / f"{stage}.log")
    expected = (directory / "reference.dol").read_bytes()
    baseline = json.loads((project_path.parent / "baseline.json").read_text())
    if len(expected) != baseline["normalized_dol_size"] or hashlib.sha1(expected).hexdigest() != baseline["normalized_dol_sha1"]:
        raise ValueError("Reference conversion differs from its pinned identity")
    actual = (directory / "rebuilt.dol").read_bytes()
    if actual != expected:
        raise ValueError("Complete reconstructed image differs from original")
    verify_load_image(original, actual)
    # Fingerprint all source, headers, manifests, and build tools, including any
    # unused headers. These are provenance, not substitutes for byte verification.
    inputs = [p for folder in ("src", "include", "config", "tools")
              for p in (ROOT / folder).rglob("*") if p.is_file() and "__pycache__" not in p.parts]
    report = dict(status="identical", target=original_path.name, original_elf_sha256=sha256(original_path),
                  initialized_data=receipts,
                  comparison="complete ELF-derived DOL and every allocated ELF byte, entry point and BSS extent",
                  progress=progress(original, units, project), units=reports, executable_layout=layout,
                  source_data_bytes=sum(b["size"] for b in blobs
                                        if b["section"] not in project["progress"]["executable_sections"]
                                        and b["type"] != 8),
                  source_bss_bytes=sum(b["size"] for b in blobs if b["type"] == 8),
                  source_blobs=[dict(b, sha256=sha256(Path(b["path"]))) if "path" in b else b for b in blobs],
                  input_sha256={str(p.relative_to(ROOT)): sha256(p) for p in sorted(inputs)},
                  compiler_executables={version: {p.name: sha256(p) for p in compiler.glob("*.exe")}
                                        for version, (compiler, _) in compilers.items()},
                  dol_size=len(actual), dol_sha1=hashlib.sha1(actual).hexdigest(),
                  compiler_release_proven=False, runtime_tested=False)
    (directory / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    result = report["progress"]
    print(f"Complete image identical. Matching code: {result['matching_code_bytes']:,} / "
          f"{result['total_executable_code_bytes']:,} bytes ({result['percent']:.6f}%).")


if __name__ == "__main__":
    build_project()
