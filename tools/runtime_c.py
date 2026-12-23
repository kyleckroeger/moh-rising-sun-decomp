"""C implementations of reviewed unsized labels in the GR8E69 runtime."""

VA_ARG = 0x801afeb8
ASYNC_INIT = 0x801affac


def runtime_section(unit):
    """Keep the original NOTYPE label separate from the compiler's sized function."""
    if unit.get("id") != "sn_va_arg":
        if "runtime_entry" in unit:
            raise ValueError("Unreviewed runtime entry")
        return None
    section = dict(name=".text", address=hex(VA_ARG), size=ASYNC_INIT - VA_ARG)
    entry = dict(name="__va_arg", address=hex(VA_ARG), type=0, size=0, binding=1)
    # Same GC profile as OSFont. No private flags, data pools or externals.
    flags = ["-char", "signed", "-O4,p", "-inline", "auto", "-sym", "on", "-nodefaults",
             "-proc", "gekko", "-fp", "hard", "-Cpp_exceptions", "off", "-enum", "int",
             "-warn", "pragmas", "-requireprotos", "-pragma", "cats off", "-D__GEKKO__",
             "-DSDK_REVISION=1", "-DRELEASE"]
    if unit != dict(id="sn_va_arg", source="src/sn/va_arg.c", category="restored_library",
                    compiler_family="GC", compiler_version="1.2.5n", compiler_flags=flags,
                    include_dirs=["include/dolphin-sdk", "include/dolphin-sdk/libc"], strip_unused=False,
                    sections=[section], externals={}, runtime_entry=entry, functions=[],
                    discarded_functions=[], undefined_in_discarded_code=[]):
        raise ValueError("Invalid runtime C manifest")
    return section


def runtime_ranges(units):
    return [s for u in units if (s := runtime_section(u))]


def check_runtime_original(unit, symbols, sections):
    section = runtime_section(unit)
    [text] = [s for s in sections if s["name"] == section["name"]]
    entry = dict(unit["runtime_entry"], address=VA_ARG, section=text["index"])
    entries = [s for s in symbols if s["name"] == entry["name"] or (
        s["section"] == text["index"] and s["type"] != 3 and s["address"] < ASYNC_INIT
        and s["address"] + max(1, s["size"]) > VA_ARG)]
    if entries != [entry]:
        raise ValueError("Original runtime entry differs or overlaps another symbol")
    for name, address, kind, size in (("__mod2u", VA_ARG - 4, 0, 0), ("PCwriteAsyncInit", ASYNC_INIT, 2, 8)):
        expected = dict(name=name, address=address, size=size, type=kind, binding=1, section=text["index"])
        if [s for s in symbols if s["name"] == name] != [expected]:
            raise ValueError("Original runtime neighbor differs")
