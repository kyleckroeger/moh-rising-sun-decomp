"""CodeWarrior compilation and shared SN linking with typed small-data externals."""
import struct
from functools import lru_cache

from formats import Elf32
from setup import ROOT


@lru_cache(maxsize=4)
def external_symbol_index(original):
    """Index the immutable parsed target once for all source-unit dependencies."""
    file_name, definitions = None, {}
    for symbol in original.symbols():
        if symbol["type"] == 4:
            file_name = symbol["name"]
        if symbol["section"]:
            key = (symbol["name"], symbol["binding"], file_name if not symbol["binding"] else None)
            definitions.setdefault(key, []).append(symbol)
    return definitions


def resolve_external(original, unit, name):
    """Resolve a context dependency, including explicitly scoped private symbols."""
    local = name in unit.get("local_externals", [])
    scope = unit.get("local_external_files", {}).get(name, unit.get("original_file"))
    key = (name, 0 if local else 1, scope if local else None)
    matches = external_symbol_index(original).get(key, [])
    if len(matches) != 1 or matches[0]["address"] != int(unit["externals"][name], 16):
        raise ValueError(f"External is not an original definition: {name}")
    return matches[0]


def compile_sdk(unit, compiler, wrapper, work, execute, *, comparison=False):
    execute("compile", wrapper, compiler / "mwcceppc.exe", "-c",
            *unit["compiler_flags"], *(["-DDECOMP_COMPARE"] if comparison else []), "-I-",
            *[f"-I{ROOT / path}" for path in unit["include_dirs"]],
            "-ir", ROOT / "src/dolphin", ROOT / unit["source"], "-o", "compiled.o")


def validate_string_fragment(unit, symbols, sections):
    """Require a single original, word-aligned MW literal in this file's scope."""
    name = unit["sdk_string_fragment"]
    owner = unit.get("original_file_index")
    if (unit.get("compiler_family") != "GC" or unit["category"] != "restored_library"
            or owner is None or name not in (".data", ".sdata")
            or sorted(s["name"] for s in unit["sections"]) != [name, ".text"]):
        raise ValueError("Expected a scoped SDK string fragment")
    record = next(s for s in unit["sections"] if s["name"] == name)
    address = int(record["address"], 16)
    locals_at_address = []
    for sym in symbols[owner + 1:]:
        if sym["type"] == 4:
            break
        if sym["address"] == address and sym["section"] and sections[sym["section"]]["name"] == name:
            locals_at_address.append(sym)
    if (record.get("type", 1) != 1 or record["size"] < 2 or address % 8 != 4
            or len(locals_at_address) != 1):
        raise ValueError("Expected a unique SDK literal at a four-byte section offset")
    literal = locals_at_address[0]
    if (literal["type"] != 1 or literal["binding"] or literal["size"] != record["size"]
            or not literal["name"].startswith("@") or not literal["name"][1:].isdigit()):
        raise ValueError("Original SDK string ownership differs")


def fragment_contents(obj):
    """Compare allocated bytes, definitions and relocation targets independent of ELF indices."""
    symbols = list(obj.symbols())

    def key(sym):
        return (obj.sections[sym["section"]]["name"], sym["name"], sym["type"],
                sym["binding"], sym["address"], sym["size"])

    payloads, definitions, relocations = [], [], []
    for section in obj.sections:
        if section["flags"] & 2 and section["size"]:
            payloads.append((section["name"], section["flags"], section["type"], obj.contents(section)))
        if section["type"] == 4:
            target = obj.sections[section["info"]]
            if target["flags"] & 2:
                for off, info, addend in struct.iter_unpack(">IIi", obj.contents(section)):
                    relocations.append((target["name"], off, info & 255, key(symbols[info >> 8]), addend))
    for sym in symbols:
        if sym["type"] in (1, 2) and sym["section"] and obj.sections[sym["section"]]["flags"] & 2:
            definitions.append(key(sym))
    return sorted(payloads), sorted(definitions), sorted(relocations)


def place_string_fragment(unit, obj, tools, work, execute):
    """Split SDK fragments inherit eight-byte section alignment even for one string."""
    name = unit["sdk_string_fragment"]
    data = next(s for s in obj.sections if s["name"] == name)
    objects = [s for s in obj.symbols() if s["section"] == data["index"] and s["type"] == 1]
    text = obj.contents(data)
    if (data["alignment"] != 8 or data["address"] or data["flags"] != 3
            or len(objects) != 1 or objects[0]["binding"]
            or objects[0]["address"] or objects[0]["size"] != len(text)
            or not objects[0]["name"].startswith("@") or not objects[0]["name"][1:].isdigit()
            or not text.endswith(b"\0") or b"\0" in text[:-1]):
        raise ValueError("Expected a single compiler-generated SDK string")
    address = next(int(s["address"], 16) for s in unit["sections"] if s["name"] == name)
    (work / "fragment.ld").write_text(
        "SECTIONS {\n.text 0 : { compiled.o(.text) }\n"
        f"{name} {address:#x} : SUBALIGN(4) {{ compiled.o({name}) }}\n}}\n")
    execute("fragment", tools / "powerpc-eabi-ld", "-r", "-T", "fragment.ld", "-o", "fragment.o")
    fragment = Elf32((work / "fragment.o").read_bytes())
    placed = next(s for s in fragment.sections if s["name"] == name)
    if (placed["address"] != address or placed["alignment"] != 4
            or fragment_contents(obj) != fragment_contents(fragment)):
        raise ValueError("SDK fragment placement changed compiler output")
    return fragment


def sdk_link_script(unit, obj, original, tools, work, execute, linked_object="compiled.o", copies={}, commons={}):
    """Zero-size anchors supply ELF section identity, never code or data bytes.

    SN's --fix-sda selects r2/r13 from the final address. SDA21
    relocations also require a section-relative definition, not SHN_ABS.
    Explicit input selectors keep anchors out of compiled data sections.
    """
    symbols = list(obj.symbols())
    small = set()
    for section in obj.sections:
        if section["type"] != 4 or not obj.sections[section["info"]]["flags"] & 2:
            continue
        for offset in range(0, section["size"], 12):
            _, info, _ = struct.unpack_from(">IIi", obj.contents(section), offset)
            symbol = symbols[info >> 8]
            if info & 255 == 109 and symbol["section"] == 0:
                small.add(symbol["name"])
    source = "fragment.o" if "sdk_string_fragment" in unit else linked_object
    script = ["SECTIONS {"]
    for section in unit["sections"]:
        name = section["name"]
        inputs = f"{source}({name})"
        if name == ".init":
            # The original startup section is writable. MW emits AX code.
            # SN takes the union of the input flags, even for empty sections.
            (work / "startup.s").write_text('.section .startup_permissions,"awx",@progbits\n')
            execute("startup", tools / "powerpc-eabi-as", "startup.s", "-o", "startup.o")
            startup = Elf32((work / "startup.o").read_bytes())
            if any(s["size"] for s in startup.sections if s["flags"] & 2):
                raise ValueError("Startup permission anchor unexpectedly contains bytes")
            inputs += " startup.o(.startup_permissions)"
        script.append(f"{name} {section['address']} : {{ {inputs} }}")
    script += [f"{name} {address:#x} : {{ {source}({name}) }}" for name, address in copies.items()]
    script += [f"{name} = {address:#x};" for name, address in commons.items()]
    originals = list(original.symbols())
    for index, (name, address) in enumerate(unit["externals"].items()):
        if name not in small:
            script.append(f"{name} = {address};")
            continue
        target = resolve_external(original, unit, name)
        section = original.sections[target["section"]]
        flags = "a" + ("w" if section["flags"] & 1 else "")
        kind = "nobits" if section["type"] == 8 else "progbits"
        anchor = f"anchor{index}"
        (work / f"{anchor}.s").write_text(
            f'.section {section["name"]},"{flags}",@{kind}\n.global {name}\n{name}:\n')
        execute(anchor, tools / "powerpc-eabi-as", f"{anchor}.s", "-o", f"{anchor}.o")
        anchor_obj = Elf32((work / f"{anchor}.o").read_bytes())
        if any(s["size"] for s in anchor_obj.sections if s["flags"] & 2):
            raise ValueError("External anchor unexpectedly contains bytes")
        script.append(f"{section['name']}.{anchor} {address} : {{ {anchor}.o({section['name']}) }}")
    for name in ("_SDA_BASE_", "_SDA2_BASE_"):
        value = next(s["address"] for s in originals if s["name"] == name)
        script.append(f"{name} = {value:#x};")
    return "\n".join(script + ["}"]) + "\n"
