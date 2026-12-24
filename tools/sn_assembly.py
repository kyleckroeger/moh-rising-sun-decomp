"""Reviewed SN assembly boundaries and symbolic references in GR8E69."""

STARTUP = 0x80035300
# A double and a paired-single load share one word of zero storage.
ZERO_START, ZERO_END = STARTUP + 0x228, STARTUP + 0x234
STARTUP_END = STARTUP + 0x368


def label(name, address, binding=1):
    return dict(name=name, address=hex(address), size=0, type=0, binding=binding)


def startup_section(unit):
    section = dict(name=".init", address=hex(STARTUP), size=STARTUP_END - STARTUP)
    aliases = [label(name, STARTUP_END - 4) for name in ("__init_vm", "__premain")]
    externals = {
        "_stack_addr": "0x8049c1e0", "_SDA2_BASE_": "0x80469220", "_SDA_BASE_": "0x80459220",
        "__init_hardware": "0x80035668", "__bss_start": "0x802edd00", "__bss_end": "0x80451220",
        "memset": "0x80266778", "__sbss_start": "0x80451f20", "__sbss_end": "0x8045279c",
        "SNDebugInit": "0x801ad24c", "DBInit": "0x80238930", "OSInit": "0x80253228",
        "__init_user": "0x8025b3f8", "__SN_Libsn_version": "0x802cc074", "OSReport": "0x80255298",
        "main": "0x8005a5b8", "exit": "0x8025b48c", "OSResetSystem": "0x80258920",
    }
    if unit != dict(id="sn_startup", source="src/sn/startup.s", category="restored_library",
                    compiler_version="3.8.1", compiler_flags=[], include_dirs=[], strip_unused=False,
                    sections=[section], externals=externals, assembly_entry=label("__start", STARTUP),
                    assembly_labels=aliases, functions=[], discarded_functions=[], undefined_in_discarded_code=[]):
        raise ValueError("Invalid SN startup manifest")
    return section


def startup_relocations():
    # These are references required of our object. The historical linked
    # executables preserve targets and displacements, not relocation records.
    calls = {0x20: "__init_hardware", 0x4c: "memset", 0x68: "memset", 0x9c: "SNDebugInit",
             0xb0: "DBInit", 0xb4: "OSInit", 0xe8: "__init_user", 0x108: "OSReport",
             0x114: "OSReport", 0x14c: "main", 0x150: "exit", 0x1ec: "OSResetSystem"}
    local = {0x18: 0x200, 0x1c: 0x234, 0xa4: 0x154, 0xd4: 0x1c0, 0xd8: 0x364, 0xe4: 0x364}
    conditional = {0x8c: 0xa4, 0x98: 0xa4, 0xc4: 0xd4, 0xd0: 0xd8, 0xf0: 0x144,
                   0x164: 0x174, 0x17c: 0x168, 0x18c: 0x168, 0x1a8: 0x198, 0x1dc: 0x1f0, 0x248: 0x2d4}
    pairs = [(0, "_stack_addr", 0), (8, "_SDA2_BASE_", 0), (0x10, "_SDA_BASE_", 0),
             (0x34, "__bss_start", 0), (0x40, "__bss_end", 0),
             (0x50, "__sbss_start", 0), (0x5c, "__sbss_end", 0),
             (0xf4, "__SN_Libsn_version", -36), (0xfc, "__SN_Libsn_version", 0),
             (0x10c, "__SN_Libsn_version", -68), (0x134, ".init", 0x144),
             (0x24c, ".init", 0x22c), (0x2d4, ".init", 0x228)]
    return relocations(".init", calls, local, conditional, pairs)


EXI = 0x801af430
EXI_END = 0x801afe54
EXI_LABELS = {
    "SNInitComm": 0, "SNInitInterrupts": 0x154, "SNQueryData": 0x19c, "SNRead": 0x224,
    "SNWrite": 0x3e0, "SNOpen": 0x578, "SNClose": 0x57c, "SNHandler": 0x580,
    "SNSelect": 0x5d4, "SNDeselect": 0x5ec, "SNWiggleSelect": 0x600, "SNSync": 0x628,
    "SNRead8": 0x63c, "SNWrite8": 0x67c, "SNRead32": 0x6b0, "SNWrite32": 0x6ec,
    "SNDVDRead_init": 0x71c, "SNDVDReadAsync_next": 0x76c, "SNDVDReadSync_next": 0x7dc,
    "SNDVDWrite_init": 0x844, "SNDVDWriteAsync_next": 0x8a8, "SNDVDWriteSync_next": 0x918,
    "SNDVDWriteNoDMA_next": 0x980,
}


def exi_section(unit):
    section = dict(name=".text", address=hex(EXI), size=EXI_END - EXI)
    labels = [label(name, EXI + offset, int(not 0x580 <= offset < 0x71c))
              for name, offset in EXI_LABELS.items()]
    externals = {
        "OSDisableInterrupts": "0x80257798", "OSRestoreInterrupts": "0x802577c0",
        "__OSMaskInterrupts": "0x80257b60", "__OSUnmaskInterrupts": "0x80257be8",
        "__OSSetInterruptHandler": "0x802577e4", "DCInvalidateRange": "0x802545a8",
        "DCFlushRange": "0x802545d4", "g_nRWasyncPhase": "0x802cc330", "g_hHandle": "0x803fee80",
    }
    if unit != dict(id="sn_exi", source="src/sn/exi.s", category="restored_library",
                    compiler_version="3.8.1", compiler_flags=[], include_dirs=[], strip_unused=False,
                    sections=[section], externals=externals, assembly_entry=labels[0],
                    assembly_labels=labels[1:], local_externals=["g_hHandle"],
                    local_external_files={"g_hHandle": "FSasync.c"},
                    functions=[], discarded_functions=[], undefined_in_discarded_code=[]):
        raise ValueError("Invalid SN EXI manifest")
    return section


def exi_relocations():
    calls = {0x1c: "OSDisableInterrupts", 0x50: "__OSMaskInterrupts", 0x138: "OSRestoreInterrupts",
             0x168: "__OSMaskInterrupts", 0x170: "__OSMaskInterrupts", 0x180: "__OSSetInterruptHandler",
             0x188: "__OSUnmaskInterrupts", 0x248: "DCInvalidateRange", 0x404: "DCFlushRange"}
    pairs = [(0x174, "SNHandler", 0)]
    pairs += [(site, "g_nRWasyncPhase", addend)
              for site, addend in [(0x20, -8), (0x28, -12), (0x3c, -16), (0x598, -16), (0x5b0, -8)]]
    pairs += [(site, "g_hHandle", -32) for site in (0x104, 0x278, 0x2c4, 0x2f8, 0x330)]
    local = {0x29c: 0x30c, 0x458: 0x4b4}
    helpers = {
        "SNWrite8": (0x88, 0x90, 0x98, 0xa0, 0xa8, 0x1d0, 0x274, 0x430, 0x438, 0x440,
                     0x534, 0x754, 0x880, 0x888, 0x890, 0x9f0),
        "SNRead8": (0x398,), "SNRead32": (0xd0, 0xd8, 0x1f8, 0x374), "SNWrite32": (0x510, 0x9cc),
        "SNDeselect": (0xec, 0x20c, 0x3b8, 0x550, 0xa0c),
        "SNSync": (0x2e4, 0x364, 0x498, 0x4fc, 0x65c, 0x69c, 0x6d0, 0x708, 0x82c, 0x968),
    }
    for name, sites in helpers.items():
        local.update((site, EXI_LABELS[name]) for site in sites)
    conditional = {0x100: 0x60, 0x28c: 0x2a0, 0x298: 0x3ac, 0x2f4: 0x2a0, 0x308: 0x3ac,
                   0x344: 0x368, 0x44c: 0x45c, 0x454: 0x544, 0x4a8: 0x45c, 0x4b0: 0x544,
                   0x4dc: 0x500, 0x5a8: 0x5c4, 0x634: 0x62c}
    # Each handshake has two polls and the same select pulses after the first read.
    initial = (0x60, 0x1a8, 0x24c, 0x408, 0x72c, 0x858)
    continuation = (0xac, 0x1d4, 0x2a0, 0x30c, 0x45c, 0x4b4, 0x784, 0x7f4, 0x8c0, 0x930, 0x998)
    for site in initial + continuation:
        first = "SNSelect" if site in initial else "SNWiggleSelect"
        for delta, name in [(0, first), (4, "SNRead8"), (16, "SNWiggleSelect"),
                            (20, "SNRead8"), (32, "SNWiggleSelect")]:
            local[site + delta] = EXI_LABELS[name]
        conditional[site + 12] = site + 4
        conditional[site + 28] = site + 16
    # Branches in the immediate word and byte loops and the selection delays.
    for tail in (0x368, 0x500, 0x9bc):
        for delta, target in ((4, 36), (28, 12), (40, 68), (64, 48)):
            conditional[tail + delta] = tail + target
    for site in (0xe8, 0x208, 0x3b4, 0x54c, 0x618, 0xa08):
        conditional[site] = site
    return relocations(".text", calls, local, conditional, pairs)


def relocations(section, calls, local, conditional, pairs):
    # R_PPC_REL24, REL14 and paired ADDR16_HI/LO operands.
    return sorted([(site, 10, name, 0) for site, name in calls.items()] +
                  [(site, 10, section, offset) for site, offset in local.items()] +
                  [(site, 11, section, offset) for site, offset in conditional.items()] +
                  [(site + half, kind, name, offset) for site, name, offset in pairs
                   for half, kind in ((2, 5), (6, 4))])


FILESERVER = 0x801af0e0
FILESERVER_END = 0x801af430
PC_STUBS = ("PCinit", "PCcreat", "PCopen", "PCclose", "PCread", "PCwrite", "PClseek",
            "PCsync", "PCreadAsync", "PCwriteAsync", "PCreadAsync2", "PCwriteAsync2")


def fileserver_section(unit):
    section = dict(name=".text", address=hex(FILESERVER), size=FILESERVER_END - FILESERVER)
    labels = [label(name, FILESERVER + offset, 0) for name, offset in (
        ("cmdFS_ACK", 0x114), ("FS_Continue", 0x134), ("cmdFS_STOP", 0x168), ("cmdFS_HostDisconnect", 0x17c))]
    labels.append(label("snInitFileserver", FILESERVER + 0x200))
    labels.extend(label(name, FILESERVER + 0x2f0 + 8 * i, int(name != "PCsync"))
                  for i, name in enumerate(PC_STUBS))
    externals = {
        "g_nRWasyncPhase": "0x802cc330", "OSReport": "0x80255298", "proviewtty": "0x801addb8",
        "cmdGo": "0x801adc04", "PCreadAsyncInit": "0x801b0128", "PCwriteAsyncInit": "0x801affac",
        "CompleteAsync": "0x801b0570",
    }
    if unit != dict(id="sn_fileserver", source="src/sn/fileserver.s", category="restored_library",
                    compiler_version="3.8.1", compiler_flags=[], include_dirs=[], strip_unused=False,
                    sections=[section], externals=externals, assembly_entry=label("snFileserver", FILESERVER),
                    assembly_labels=labels, functions=[], discarded_functions=[], undefined_in_discarded_code=[]):
        raise ValueError("Invalid SN file server manifest")
    return section


def fileserver_relocations():
    calls = {0xd0: "OSReport", 0xd8: "proviewtty", 0x164: "cmdGo", 0x1d8: "PCreadAsyncInit",
             0x1e0: "PCwriteAsyncInit", 0x1e8: "CompleteAsync", 0x1fc: "cmdGo", 0x2d8: "OSReport"}
    local = {0xd4: 0x6c, 0xdc: 0x6c, 0xf4: 0xc4, 0x110: 0x6c, 0x178: 0x6c,
             0x194: 0x134, 0x1dc: 0x1ec, 0x1e4: 0x1ec}
    conditional = {4: 0x198, 0x84: 0x74, 0x90: 0x9c, 0xb8: 0xe0, 0xcc: 0xd8, 0xe8: 0xf8,
                   0x1b8: 0x1e8, 0x1c0: 0x1d8, 0x1c8: 0x1e0, 0x1d4: 0x1e0}
    pairs = [(site, "g_nRWasyncPhase", offset) for site, offset in (
        (0x0c, -304), (0x24, -176), (0x60, -152), (0xbc, -148), (0xec, -120),
        (0xfc, -276), (0x144, -152), (0x16c, -152), (0x180, -152), (0x2d0, -95))]
    for i, name in enumerate(PC_STUBS):
        pairs.append((0x204 + 16 * i, name, 0))
        local[0x2f0 + 8 * i] = 0x2c4
    return sorted([(0x154, 11, "cmdGo", 0)] + relocations(".text", calls, local, conditional, pairs))


EABI = EXI_END
VENEER_START = 0x801afe9c
EABI_END = 0x801afeb8
VENEERS = [
    ("__shr2u", "__lshrdi3", "0x8026c298"), ("__div2i", "__divdi3", "0x8026bc6c"),
    ("__shl2i", "__ashldi3", "0x8026bbec"), ("__mod2i", "__moddi3", "0x8026c2d8"),
    ("__shr2i", "__ashrdi3", "0x8026bc2c"), ("__div2u", "__udivdi3", "0x8026c82c"),
    ("__mod2u", "__umoddi3", "0x8026cd10"),
]


def eabi_section(unit):
    section = dict(name=".text", address=hex(EABI), size=EABI_END - EABI)
    split = dict(name=".rodata", address="0x802b8410", size=8)
    labels = [label(name, VENEER_START + 4 * i) for i, (name, _, _) in enumerate(VENEERS)]
    externals = {name: address for _, name, address in VENEERS}
    if unit != dict(id="sn_eabi", source="src/sn/eabi.s", category="restored_library",
                    compiler_version="3.8.1", compiler_flags=[], include_dirs=[], strip_unused=False,
                    sections=[section, split], externals=externals,
                    assembly_entry=label("__cvt_fp2unsigned", EABI), assembly_labels=labels,
                    functions=[], discarded_functions=[], undefined_in_discarded_code=[]):
        raise ValueError("Invalid SN EABI manifest")
    return section


def eabi_relocations():
    # The double uses a signed low half. Both paths branch within this object.
    result = [(6, 6, ".rodata", 0), (10, 4, ".rodata", 0),
              (0x18, 11, ".text", 0x2c), (0x28, 10, ".text", 0x40)]
    for i, (_, name, _) in enumerate(VENEERS):
        result.append((VENEER_START - EABI + 4 * i, 10, name, 0))
    return result


CONTEXT = 0x801aeaa4
CONTEXT_END = 0x801af0d8


def context_section(unit):
    section = dict(name=".text", address=hex(CONTEXT), size=CONTEXT_END - CONTEXT)
    if unit != dict(id="sn_context", source="src/sn/context.s", category="restored_library",
                    compiler_version="3.8.1", compiler_flags=[], include_dirs=[], strip_unused=False,
                    sections=[section], externals={"g_hHandle": "0x803fee80"},
                    assembly_entry=label("snIsSNTDEV", CONTEXT), local_externals=["g_hHandle"],
                    local_external_files={"g_hHandle": "FSasync.c"},
                    functions=[], discarded_functions=[], undefined_in_discarded_code=[]):
        raise ValueError("Invalid SN context manifest")
    return section


def context_relocations():
    local = {0x2dc: 0x2e8, 0x418: 0x628, 0x460: 0x628, 0x574: 0x628, 0x584: 0x590,
             0x5bc: 0x608, 0x5e8: 0x604, 0x5f0: 0x608, 0x5f8: 0x608, 0x600: 0x608}
    conditional = {0x1c: 0x134, 0x30: 0xb4, 0x1dc: 0x260, 0x270: 0x28c, 0x280: 0x28c,
                   0x290: 0x298, 0x2a8: 0x628, 0x2d4: 0x2e0, 0x2f8: 0x41c, 0x300: 0x464,
                   0x3c0: 0x5c0, 0x3c8: 0x5c0, 0x554: 0x588, 0x55c: 0x588,
                   0x568: 0x578, 0x570: 0x578, 0x57c: 0x590, 0x594: 0x5a0, 0x5a8: 0x608,
                   0x5c4: 0x604, 0x5e4: 0x5fc, 0x618: 0x628}
    # Immediate and indexed access tests share four width paths.
    for site, counts in ((0x310, (4, 6, 8, 4)), (0x46c, (4, 8, 13, 4))):
        for target, count in zip((0x5ec, 0x5f4, 0x5fc, 0x604), counts):
            for _ in range(count):
                conditional[site] = target
                site += 8
    for site in (0x3ec, 0x404, 0x434, 0x44c):
        local[site] = 0x264
        conditional[site + 8] = conditional[site + 16] = 0x608
    return relocations(".text", {}, local, conditional, [(0, "g_hHandle", -0x8860)])


RESUME = 0x801adc04
RESUME_END = 0x801ae3f4


def resume_section(unit):
    section = dict(name=".text", address=hex(RESUME), size=RESUME_END - RESUME)
    externals = {"SN_ISI": "0x802cc088", "SN_BUFFERED_TTY": "0x802cc094",
                 "EnableMetroTRKInterrupts": "0x801ad1e8", "snIsSNTDEV": "0x801aeaa4"}
    if unit != dict(id="sn_resume", source="src/sn/resume.s", category="restored_library",
                    compiler_version="3.8.1", compiler_flags=[], include_dirs=[], strip_unused=False,
                    sections=[section], externals=externals, assembly_entry=label("cmdGo", RESUME),
                    assembly_labels=[label("proviewtty", RESUME + 0x1b4)],
                    functions=[], discarded_functions=[], undefined_in_discarded_code=[]):
        raise ValueError("Invalid SN resume manifest")
    return section


def resume_relocations():
    calls = [(0x1e4, "EnableMetroTRKInterrupts", -0x178), (0x3f0, "snIsSNTDEV", 0x138),
             (0x40c, "snIsSNTDEV", 0x10), (0x454, "snIsSNTDEV", 0x138), (0x468, "snIsSNTDEV", 0x10)]
    local = {0x20: 0x218, 0x24: 0x25c, 0x138: 0x1d8, 0x144: 0x170, 0x158: 0x1d8,
             0x16c: 0x1d8, 0x184: 0, 0x198: 0x1d8, 0x1b0: 0}
    conditional = {8: 0x18, 0xe0: 0x170, 0xf4: 0x148, 0xfc: 0x148, 0x10c: 0x148,
                   0x114: 0x148, 0x130: 0x170, 0x150: 0x164, 0x190: 0x1a4, 0x1c0: 0x1d0,
                   0x1cc: 0x1c4, 0x288: 0x358, 0x3e8: 0x418, 0x3f8: 0x414, 0x444: 0x474,
                   0x450: 0x458, 0x500: 0x5d0}
    pairs = [(0x44, "SN_ISI", -8), (0xe4, "SN_BUFFERED_TTY", 0)]
    branches = [(site, 10, name, offset) for site, name, offset in calls]
    return sorted(branches + relocations(".text", {}, local, conditional, pairs))


MONITOR = 0x801ad070
MONITOR_END = 0x801adc04


def monitor_section(unit):
    section = dict(name=".text", address=hex(MONITOR), size=MONITOR_END - MONITOR)
    labels = [label("EnableMetroTRKInterrupts", MONITOR + 0x178),
              label("SNDebugInit", MONITOR + 0x1dc), label("SNDebugBoot", MONITOR + 0x42c),
              label("cmdNop", MONITOR + 0x554), label("cmdRecvMem", MONITOR + 0x628),
              label("cmdSendMem", MONITOR + 0x6c4), label("cmdThreadList", MONITOR + 0x8a0, 0),
              label("cmdReset", MONITOR + 0x9c4), label("tunerprotocol", MONITOR + 0xa14)]
    externals = {
        "SN_ISI": "0x802cc088", "g_nRWasyncPhase": "0x802cc330", "PCrwAsyncNextPh": "0x801b05c4",
        "g_hHandle": "0x803fee80", "__RAS_OSDisableInterrupts_begin": "0x80257798",
        "__RAS_OSDisableInterrupts_end": "0x802577a4", "OSReport": "0x80255298",
        "SNInitEXI2TCHandler": "0x801b0774", "SNDVDEmuInitDSIHandler": "0x801b0cdc",
        "WriteUARTN": "0x8023f68c", "InitializeUART": "0x8023f61c", "SNDVDEmuInit": "0x801b0cbc",
        "SN_DSI": "0x802cc08c", "SN_ALIGNMENT": "0x802cc090", "checkexternal": "0x801ae78c",
        "PPCHalt": "0x80231658", "snInitFileserver": "0x801af2e0", "DCFlushRange": "0x802545d4",
        "PCinit": "0x801af3d0", "ICInvalidateRange": "0x8025468c", "proviewtty": "0x801addb8",
        "bConnected": "0x802cc09c", "cmdGo": "0x801adc04", "DCInvalidateRange": "0x802545a8",
        "SNDVDEmuControl": "0x801b0d58",
    }
    if unit != dict(id="sn_monitor", source="src/sn/monitor.s", category="restored_library",
                    compiler_version="3.8.1", compiler_flags=[], include_dirs=[], strip_unused=False,
                    sections=[section], externals=externals, assembly_entry=label("DBcallback", MONITOR + 0x88, 0),
                    assembly_labels=labels, local_externals=["g_hHandle"],
                    local_external_files={"g_hHandle": "FSasync.c"},
                    functions=[], discarded_functions=[], undefined_in_discarded_code=[]):
        raise ValueError("Invalid SN monitor manifest")
    return section


def monitor_relocations():
    calls = {0xc4: "PCrwAsyncNextPh", 0x1b0: "OSReport", 0x1c0: "SNInitEXI2TCHandler",
             0x1c4: "SNDVDEmuInitDSIHandler", 0x284: "SNDVDEmuInit", 0x394: "snInitFileserver",
             0x528: "cmdGo", 0x698: "DCFlushRange", 0x6a4: "ICInvalidateRange",
             0x788: "DCFlushRange", 0xa60: "DCInvalidateRange", 0xb14: "SNDVDEmuControl"}
    local = {0xc8: 0x164, 0x288: 0x2a0, 0x380: 0x360, 0x4a8: 0x51c, 0x4b0: 0x51c,
             0x4e8: 0x51c, 0x4f0: 0x51c, 0x544: 0x54c, 0x678: 0x6ac, 0x730: 0x798,
             0x75c: 0x78c, 0x934: 0x920, 0x960: 0x94c, 0x9dc: 0x9c4, 0xa4c: 0xa1c, 0xaa4: 0xa34}
    for site in (0x2a8, 0x5b8, 0x5fc, 0x684, 0x734, 0x764, 0xad8):
        local[site] = 0  # Private copy helper at the start of this window.
    conditional = {
        0xc: 0x4c, 0x14: 0x4c, 0x1c: 0x4c, 0x38: 0x2c, 0x64: 0x58,
        0xac: 0x164, 0xc0: 0xcc, 0xdc: 0xfc, 0xe4: 0xfc, 0xf8: 0x164,
        0x124: 0x140, 0x134: 0x140, 0x154: 0x164, 0x1bc: 0x1c8,
        0x20c: 0x2a0, 0x21c: 0x2a0, 0x22c: 0x28c, 0x368: 0x384, 0x374: 0x394,
        0x458: 0x448, 0x464: 0x470, 0x48c: 0x4b4, 0x4cc: 0x4f4, 0x524: 0x440,
        0x648: 0x67c, 0x654: 0x67c, 0x660: 0x67c, 0x68c: 0x690, 0x6dc: 0x6e8,
        0x700: 0x760, 0x70c: 0x734, 0x718: 0x734, 0x73c: 0x78c, 0x758: 0x74c,
        0x770: 0x780, 0x77c: 0x78c, 0x814: 0x860, 0x850: 0x860, 0x85c: 0x828,
        0x8b4: 0x988, 0x924: 0x938, 0x950: 0x964, 0x978: 0x988, 0x984: 0x8dc,
        0xa10: 0xa14, 0xa3c: 0xa34, 0xa50: 0xaa8, 0xb20: 0xb34,
    }
    for site in (0x61c, 0x7a8, 0x7f0, 0x890, 0x9b8, 0xb00, 0xb58):
        conditional[site] = 0x52c  # Common send error path.
    for site in (0x4a0, 0x4e0, 0x53c):
        conditional[site] = site + 12
        calls[site + 4] = "OSReport"
        calls[site + 12] = "proviewtty"
    pairs = [(0xb0, "g_nRWasyncPhase", 0), (0x118, "__RAS_OSDisableInterrupts_begin", 0),
             (0x128, "__RAS_OSDisableInterrupts_end", 0), (0x238, "WriteUARTN", 0),
             (0x254, "InitializeUART", 0), (0x2bc, ".text", 0x88), (0x350, "PPCHalt", 0),
             (0x384, "PPCHalt", 0), (0x4f4, "bConnected", 0), (0x9e0, "bConnected", 0)]
    pairs.extend((site, "g_hHandle", -0x8860) for site in (0xcc, 0x188, 0x1ec, 0x42c))
    pairs.extend((site, "g_hHandle", -64) for site in (0xa54, 0xa88, 0xacc))
    pairs.extend((site, "SN_ISI", offset) for site, offset in (
        (0x9c, -8), (0x1a8, 0xe0), (0x200, 0x18), (0x210, 0x34), (0x220, 0x50),
        (0x358, 0x6c), (0x490, 0xf4), (0x4d0, 0x10d), (0x508, 0x88), (0x52c, 0x16a), (0x570, 0xd8)))
    for site, name in ((0x2e8, "SN_DSI"), (0x304, "SN_ISI"), (0x320, "SN_ALIGNMENT")):
        pairs.append((site, name, 0))
        conditional[site + 16] = site + 28
    for base, call in ((0x398, "DCFlushRange"), (0x3d8, "ICInvalidateRange")):
        for i, name in enumerate(("WriteUARTN", "InitializeUART", "PCinit", "PPCHalt")):
            pairs.append((base + 16 * i, name, 0))
            calls[base + 16 * i + 12] = call
    # The vector installer starts 64 bytes after the checkexternal label.
    return sorted([(0x33c, 10, "checkexternal", 0x40)] +
                  relocations(".text", calls, local, conditional, pairs))


VECTORS = 0x801ae3f4
VECTORS_END = 0x801aeaa4
# Both copied templates include a 16-byte zero tail following rfi.
VECTOR_ZEROS = ((VECTORS + 0x44, VECTORS + 0x54), (VECTORS + 0xf4, VECTORS + 0x104))


def vectors_section(unit):
    section = dict(name=".text", address=hex(VECTORS), size=VECTORS_END - VECTORS)
    externals = {
        "SN_FPE": "0x802cc098", "g_hHandle": "0x803fee80", "cmdGo": "0x801adc04",
        "_SDA2_BASE_": "0x80469220", "_SDA_BASE_": "0x80459220", "CompleteAsync": "0x801b0570",
        "SN_ISI": "0x802cc088", "OSReport": "0x80255298", "proviewtty": "0x801addb8",
        "snFileserver": "0x801af0e0", "snIsSNTDEV": "0x801aeaa4", "SNDebugBoot": "0x801ad49c",
        "PPCHalt": "0x80231658", "DCFlushRange": "0x802545d4", "ICInvalidateRange": "0x8025468c",
        "EnableMetroTRKInterrupts": "0x801ad1e8",
    }
    labels = [label("ISIentry", VECTORS + 0x56c), label("DSIentry", VECTORS + 0x584)]
    if unit != dict(id="sn_vectors", source="src/sn/vectors.s", category="restored_library",
                    compiler_version="3.8.1", compiler_flags=[], include_dirs=[], strip_unused=False,
                    sections=[section], externals=externals, assembly_entry=label("checkexternal", VECTORS + 0x398),
                    assembly_labels=labels, local_externals=["g_hHandle"],
                    local_external_files={"g_hHandle": "FSasync.c"},
                    functions=[], discarded_functions=[], undefined_in_discarded_code=[]):
        raise ValueError("Invalid SN vector manifest")
    return section


def vectors_relocations():
    calls = {0x244: "cmdGo", 0x278: "CompleteAsync", 0x2cc: "OSReport", 0x2d4: "proviewtty",
             0x344: "snFileserver", 0x38c: "cmdGo", 0x4f0: "OSReport", 0x4f4: "PPCHalt",
             0x4f8: "proviewtty", 0x4fc: "PPCHalt", 0x53c: "DCFlushRange",
             0x54c: "ICInvalidateRange", 0x558: "ICInvalidateRange"}
    # The copied program vector branches to NOA_ProgramExc in BSS.
    branches = [(0xb0, 10, "g_hHandle", -0x158), (0x35c, 10, "snIsSNTDEV", 0x29c),
                (0x3d4, 10, "SNDebugBoot", 0x14), (0x2e0, 11, "cmdGo", 0x188),
                (0x2e8, 11, "cmdGo", 0xd8), (0x30c, 11, "cmdGo", 0), (0x3b8, 11, "SNDebugBoot", 0x14)]
    for site in (0x1a0, 0x690):
        branches.extend([(site, 10, "cmdGo", 0x5dc), (site + 4, 10, "cmdGo", 0x41c)])
    local = {0x34: 0x38, 0xe4: 0xe8, 0x274: 0x3a0, 0x2d0: 0x2d8,
             0x2d8: 0x398, 0x318: 0x3a0, 0x580: 0x5f8, 0x6ac: 0x1d8}
    conditional = {0x80: 0xb4, 0x98: 0xb4, 0x224: 0x278, 0x230: 0x248, 0x250: 0x3a0,
                   0x284: 0x348, 0x2a4: 0x2dc, 0x2c8: 0x2d4, 0x2f0: 0x31c, 0x328: 0x340,
                   0x364: 0x390, 0x3f8: 0x42c, 0x43c: 0x460, 0x45c: 0x450, 0x468: 0x438,
                   0x48c: 0x480, 0x4b0: 0x4a4, 0x4d0: 0x500, 0x4d8: 0x4c8, 0x4ec: 0x4f8, 0x5b8: 0x5d8}
    for site in (0x294, 0x29c, 0x320, 0x334, 0x33c, 0x34c, 0x358):
        conditional[site] = 0x398
    pairs = [(0x20, ".text", 0x104), (0x84, "SN_FPE", 0), (0xd0, ".text", 0x104),
             (0x188, "g_hHandle", -0x8880), (0x1d8, "_SDA2_BASE_", 0), (0x1e0, "_SDA_BASE_", 0),
             (0x2b8, "SN_ISI", 0x12d), (0x3a0, "SN_ISI", -8), (0x3bc, "SN_ISI", 0xd8),
             (0x3fc, ".text", 0x584), (0x440, ".text", -4), (0x46c, ".text", 0x50),
             (0x498, "g_hHandle", -0x15c), (0x4bc, "g_hHandle", -0x15c), (0x4dc, "SN_ISI", 0x144),
             (0x51c, ".text", 0x54), (0x590, ".text", 0x5a0),
             (0x5c4, "EnableMetroTRKInterrupts", -0x100), (0x674, "g_hHandle", -0x8880)]
    pairs.extend((site, "g_hHandle", -0x8860) for site in (0x104, 0x578, 0x5a8, 0x5f0))
    return sorted(branches + relocations(".text", calls, local, conditional, pairs))


# Only these two input boundaries have evidence for 16-byte linker alignment.
# The leading gap changes length in the stub executable.
SN_ALIGNMENT = {
    "sn_monitor": ("startup_MallocInit", 0x801ad06c, MONITOR),
    "sn_fileserver": ("sn_context", CONTEXT_END, FILESERVER),
}


def check_alignment(image, start, end):
    """Require an unlabelled zero interval after blr up to the next 16-byte boundary."""
    [text] = [s for s in image.sections if s["name"] == ".text"]
    offset = start - text["address"]
    if (start % 4 or start >= end or ((start + 15) & ~15) != end or
            offset < 4 or end + 4 > text["address"] + text["size"]):
        raise ValueError("Invalid SN alignment extent")
    data = image.contents(text)
    stop = offset + end - start
    if (data[offset - 4:offset] != bytes.fromhex("4e800020") or
            any(data[offset:stop]) or not any(data[stop:stop + 4])):
        raise ValueError("SN alignment bytes differ")
    if any(s["section"] == text["index"] and s["type"] != 3 and s["address"] < end
           and s["address"] + max(1, s["size"]) > start for s in image.symbols()):
        raise ValueError("SN alignment overlaps a symbol")


# Complete section, required relocation table and adjacent original labels.
# Every tuple is specific to the US DVD build. No inferred function lengths.
SN_UNITS = {
    "sn_startup": (startup_section, startup_relocations, ()),
    "sn_monitor": (monitor_section, monitor_relocations, (("cmdGo", MONITOR_END),)),
    "sn_vectors": (vectors_section, vectors_relocations, (("cmdGo", RESUME), ("snIsSNTDEV", CONTEXT))),
    "sn_resume": (resume_section, resume_relocations, (("tunerprotocol", RESUME - 0x180),)),
    "sn_context": (context_section, context_relocations,
                   (("DSIentry", CONTEXT - 0x12c), ("snFileserver", FILESERVER))),
    "sn_fileserver": (fileserver_section, fileserver_relocations, (("SNInitComm", EXI),)),
    "sn_exi": (exi_section, exi_relocations, (("PCwriteAsync2", EXI - 8), ("__cvt_fp2unsigned", EXI_END))),
    "sn_eabi": (eabi_section, eabi_relocations, (("SNDVDWriteNoDMA_next", 0x801afdb0), ("__va_arg", EABI_END))),
}
