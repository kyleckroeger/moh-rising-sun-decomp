"""Validate the interior entry points of the two shared GCC EABI routines."""


def shared_gpr_entries(unit):
    """Require complete suffixes of both GCC EABI helpers, each spanning 76 bytes."""
    if "gpr_entries" not in unit and unit.get("source") != "src/libgcc/eabi-gpr.S":
        return []
    if (unit["category"] != "restored_library" or unit["source"] != "src/libgcc/eabi-gpr.S"
            or unit.get("compiler_family", "ProDG") != "ProDG" or unit["strip_unused"]
            or unit.get("original_file") != "eabi.asm" or unit.get("original_file_index") != 4913
            or unit["discarded_functions"] or unit.get("linkonce_destructor")
            or unit["externals"] or unit["undefined_in_discarded_code"]
            or unit["sections"] != [{"name": ".text", "address": "0x8026d1a8", "size": 152}]):
        raise ValueError("Expected the standalone GCC EABI register helpers")
    owners, entries = [], []
    for prefix, start in (("_savegpr_", 0x8026d1a8), ("_restgpr_", 0x8026d1f4)):
        for n in range(14, 32):
            offset = 4 * (n - 14)
            dest = owners if not offset else entries
            dest.append(dict(name=prefix + str(n), address=hex(start + offset),
                             size=76 - offset, binding=1))
    if unit["functions"] != owners or unit.get("gpr_entries") != entries:
        raise ValueError("Incomplete or misordered GCC register entry points")
    return [(f["name"], int(f["address"], 16), f["size"], f["binding"]) for f in entries]
