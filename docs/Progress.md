# Progress reports and decomp.dev

The project exports the [objdiff report v2 schema](https://github.com/encounter/objdiff/blob/0c48d711c7bd51f791b353d7d85ba948b277e2f2/objdiff-core/protos/report.proto)
using its own byte-verification tooling. GitHub Actions uploads `report.json` in
an artifact named `GR8E69_report`, as required by the
[decomp.dev integration guide](https://decomp.wiki/tools/decomp-dev).
There is no decomp.dev-specific repository metadata file.

For local compiler experiments on partials, see the
[matching lab](MatchingLab.md). Its diagnostics are separate from the
progress report.

## Startup code

The GR8E69 executable has 908 bytes in `.init`. The 36-byte
[`__init_hardware` function](Dolphin.md#restored-sdk-assembly-functions)
is the only sized function there. The [entry sequence](../src/sn/startup.s)
supplies the preceding 872 bytes. Its native section has the same writable
and executable flags as the target. The build checks all 908 bytes.
Code coverage excludes the 12 bytes of overlapping zero constants read
by the floating-point initialization code.

A standalone SDK startup fragment must provide native `.init` code.
CodeWarrior emits executable, read-only input. SN combines its permissions
with an empty writable executable section to reproduce the original
writable `.init` output. The verifier rejects an anchor containing any
allocated bytes. The linked section must match the original permissions,
type, address range, function records and bytes. Both `.init` and `.text`
count toward the same fixed code denominator and are excluded from
initialized data totals.

## Skin matrix assembly

The two [skin matrix routines](Rendering.md#skin-matrix-generation-evidence)
have global `STT_NOTYPE` labels with size zero. Each manifest preserves
that record in `assembly_entry` and leaves `functions` empty. The 216 and
684 bytes are complete native `.text` sections. Each fills the interval
between two independently sized functions. The [boundary tests](../tests/test_executable_boundaries.py)
check direct calls, the alternate return path and the relocated table.
These two sections must be linked together in the image.
The normal C and C++ matching rules still apply to every compiler-built unit.

The [verifier](../tools/native_assembly.py) pins both manifests and checks
the original labels, the native labels and all relocations. ProDG 3.8.1
`NgcAs` assembles the sources directly. The table references use HA/LO
relocations. The call uses REL24 and the two local branches use REL14.
The [second-layout check](../tests/test_skin_assembly.py) relinks the same
objects with `ngcld` at the addresses from `MOH3RDC.ELF`. Only the DVD
layout enters the complete-image comparison and progress totals.

The skin sections contribute 900 bytes to reconstructed game code. The
external table contributes no code credit.

## SN runtime assembly

The [eight SN sections](research/sn-runtime-layout.md#native-entry-and-exi-transfers)
contribute 12,668 instruction bytes to restored library code. Each is an
explicitly reviewed region with no sized function records. The
[manifest checks](../tools/sn_assembly.py) pin every label, local binding,
dependency and relocation. A local address from `FSasync.c` anchors
references to unnamed storage. The anchor identifies the address only.
It conveys no ownership of that file's code or data. The
[SN EABI section](research/sn-runtime-layout.md#unsigned-conversion-and-eabi-branches)
also owns a separate, uncredited eight-byte floating-point constant.

[Native tests](../tests/test_sn_assembly.py) relink the same objects at the
addresses of both companion executables. They also check that changes to
the labels, relocation targets and embedded constants fail verification.
The original layout and complete image check remain mandatory.

The snapshot's `unsized_assembly_bytes` is a subset of the matching total.
The public report shows section items for these units. It counts neither
the entry labels nor their aliases as sized functions. The 12 bytes of startup
constants and two 16-byte vector tails remain visible as separate
uncredited ranges in the fixed denominator.

The linker aligns the monitor and file server starts to 16 bytes. This
generates four and eight bytes respectively. Both intervals are excluded
from code credit. The private reconstruction report records these ranges
under `executable_layout.alignment` and every original executable fragment
under `executable_layout.original`. Tests check that the latter cover
exactly the registered partial functions, including adjacent ones that
share a fragment. This check covers executable sections only. The build
still reads original data from other sections.

## Unsized runtime C helper

The [variable argument helper](research/sn-runtime-layout.md#variable-argument-helper)
has a global, unsized label in the original ELF. The [verifier](../tools/runtime_c.py)
checks the label and both neighbors. It requires a single 244-byte compiler
function, no code relocations and the same compiler profile as `OSFont`.
The original label stays unsized. The public report presents the verified
code as section coverage, recorded separately in `unsized_c_bytes` and
included once in the restored library total.

## Native SN destructor sections

For an implicitly generated virtual destructor, ProDG can emit the entire
function in a weak `.gnu.linkonce.t._._<class>` section alongside its native
class table. The opt-in `linkonce_destructor` manifest field requires a
matching `.gnu.linkonce.d._vt.<class>` table for every destructor in the unit.
Each input section must have one weak function at offset zero covering the
entire executable section, with the original size. The compiler's section
order must match the original address order. Regular text in that object must
consist solely of declared, absent, unused functions. All dependency and
relocation checks still apply.

The native linker places these destructors in `.text` and strips unused code.
Each final function must have the original global binding, address, size and
bytes. Each complete class table is checked separately as initialized data.
The section mapping adds no code credit of its own.

## SN unnamed namespaces

Two [STLport map specializations](STLport.md#loader-and-skeleton-string-maps)
use file-local comparators. The opt-in `anonymous_comparator` check handles
the varying six-character suffix SN adds after the source filename. It
requires a consistent suffix across all functions in each object and linked
image. Only the verifier compares these suffixes by scope. Native symbols,
instructions, relocations and the original function names in the manifests
stay intact. This applies only to the text-only ProDG 3.8.1 tree units with
the two recorded filenames, no discarded code and no symbol stripping.

## Verification boundary

The public workflow validates a **locally verified snapshot**. It does not have
the original executables and does not rerun the proprietary compiler toolchain.
`progress/GR8E69.snapshot.json` records hashes of every source file, header,
configuration file and build script, plus verified unit counts and object hashes.
Snapshot schema 3 includes a selected executable-symbol map for unfinished
code and source-pinned comparison receipts, generated from the pinned original
during capture.
Changes, additions and removals in those directories make CI fail until someone
with the pinned original completes verification and refreshes the snapshot.
Documentation-only changes do not require rebuilding.

To refresh after an accepted source/tooling change, on a supported local machine:

```sh
python3 tools/reconstruct.py
python3 tools/comparisons.py
python3 -m unittest discover -s tests -v
python3 tools/progress_report.py --capture
```

Capture recompiles registered comparisons with pinned tools, then records their
complete-function measurements and artifact hashes. It also rechecks the complete
rebuilt image against its pinned identity, original
load layout, source ranges and compiled unit hashes/bytes. It emits only selected
public metadata, never original bytes or local filesystem paths. Commit the
snapshot with the source change. Maintainers must review snapshot updates;
fingerprints detect stale inputs, not fabricated assertions or a malicious verifier.

CI runs the tests, checks the complete input inventory and generates the objdiff
report. Anyone can reproduce that public export without a game image:

```sh
python3 tools/progress_report.py
```

## Counting rules

Both discs of the US revision 0 release contain [the same `MOH3RDVD.ELF`](initial-audit.md#disc-comparison).
The report counts its 2,492,032 allocated executable bytes once, so every
match applies to both discs. Credit requires verified, nonoverlapping source
for a complete function, the [runtime C helper](#unsized-runtime-c-helper)
or a reviewed assembly region from the [skin pair](#skin-matrix-assembly)
or [SN runtime](#sn-runtime-assembly).
Restored library code and reconstructed game code are distinct
categories. Accepted units may be fragments of an original translation unit.
Their categories describe accepted ranges, so 100% within an accepted category
does not mean all game code or all library code is done.

The [GCC register helpers](Libgcc.md#shared-eabi-register-routines) have two
nonoverlapping owners. Each owner has 17 additional entry labels for the
same instructions. The `gpr_entries` list is restricted to those precise
suffixes. The object, link and dependency checks include all of them.
Only the two owners in `functions` enter the progress totals. Partial
acceptance of an overlap group is rejected.

Several fragments of one original ProDG file can emit the same literal pool.
For example, the [sound initializers](Sound.md#event-pools-and-gunshots) all
use one allocator label. The owner declares its complete `.rodata` section.
Each other emitter adds `"shared_from": "moh_init_script"` to the identical
section declaration. A copy may also occupy a complete named read-only
subsection with `target_name` set to `.rodata`, as in `moh_vocal_manager`.
Its extent must equal the owner's entire pool. When the owner also emits
that named subsection, the complete section declarations must agree except
for `shared_from`. For example, `script_soldier_attach` owns the two hand
strings used by `script_mmg_props` and `script_detach_soldier_item`.
Both units must identify the same original file record,
category, compiler, flags and include paths. Every compiled copy must match the
original bytes. Only the owner's copy enters the image and data totals.
Subranges, chains of owners, writable sections and code cannot use this rule.

Unreconstructed code is represented by named file groups, explicitly unassigned
function groups, shared entry-point groups, and unidentified code/padding ranges.
See [the code map](CodeMap.md) for evidence and limitations. Unmeasured ranges are
generated
inventory units with zero matching credit. Registered comparison functions are
removed from these inventory groups and displayed in source comparison units.
Their ranges plus linked source and comparison source must partition the complete
executable with no gaps or overlaps. Inferred file
groups are labeled; their game vs. library ownership is not exhaustively
classified. Data, BSS and original context earn no code credit. Unknown total
function/unit/data counts are omitted rather than inferred from overlapping
symbol entries, synthetic navigation groups or partial source boundaries.
The report distinguishes three measures:

- `matched_code` counts complete byte-exact functions, including exact-unlinked
  source, and the verified assembly instruction ranges.
- `complete_code` counts source ranges linked into the verified image.
- `fuzzy_match_percent`: pinned objdiff similarity, weighted by **target function
  size**, plus 100% for exact source and 0% for unmeasured ranges. This is not an
  estimate of completed code or proof of semantic equivalence.

Accepted game/library fragments and unlinked game/library comparisons have
separate categories. Data is checked but does not affect these code measures.
The snapshot's original `progress` block continues to describe the exact linked
build; its `comparisons` receipt adds the unlinked measurements used by the exporter.
The percentages exclude the other executables and disc-specific content.
Gameplay and disc swapping remain untested.

## Partial source workflow

1. Put readable source in `src/` and shared interfaces in `include/`. Guard
   unfinished bodies and comparison-only helpers with `DECOMP_COMPARE` when
   necessary to keep existing exact units unchanged. Record evidence and open
   questions in a topic document.
2. Add a manifest to the `comparisons.json` registry. It uses the exact-build
   manifest's sections, functions, externals and discard inventories, with a
   `profile_from` reference to an accepted unit instead of private compiler flags.
   Declare **all** retained functions, complete original ranges, generated data,
   absent inline bodies and dependencies. `comparison_functions` selects whole
   functions to measure. Other emitted functions must be previously linked,
   byte-exact context from explicit `context_units`; they earn no second credit.
3. Run `python3 tools/comparisons.py`. Local output in `build/comparisons/`
   includes native objects, native links, byte counts/hashes, compiler logs and
   objdiff JSON. Inspect it while iterating. A nonexact function is a successful
   comparison result, not a failed match-build requirement.
4. Run the complete source build and tests, then capture the public snapshot.
   Capture reproduces comparisons, pins their inputs/tool versions/hashes and
   publishes selected metadata only. CI validates those receipts and exports
   the report; it does not run the proprietary compiler or possess originals.

Both ProDG and CodeWarrior (`GC`) can build comparison units. Each reuses the
compiler family, version, flags and include directories of its accepted profile.
The only added compiler definition is `DECOMP_COMPARE`. Both use the SN linker.
The [VM vector restore](research/library-restoration.md#exception-vectors-and-page-tables)
moved from a CodeWarrior comparison into the verified build.
The small-data externals and their bindings pass the same checks as linked units.

Comparisons require a contiguous original `.text` range, complete named function
coverage and **exact generated data**. Code size
may differ, provided all retained code is accounted for. Unchanged linked context
must retain its original addresses and bytes; a size change that moves that
context fails until the source is split into an independently evidenced fragment.
BSS comparisons retain NOBITS sections and must match complete original object
names, bindings, addresses, sizes and source-file ownership. Diagnostic wrappers
preserve those sections and symbols; BSS is never represented as initialized data
or credited as code.

ProDG 3.8.1 drops the size metadata on a compiler-generated small-data guard.
The explicit `standalone_small_bss_guard` manifest option permits exactly one
local `_.tmp_<index>.<suffix>` NOTYPE guard occupying a complete, four-byte,
four-aligned `.sbss` section. Both native object and native link are checked.
Its extent comes from that dedicated section, then must match an independently
sized original guard in the pinned source-file record; the guard index remains
significant. Other unsized labels, aliases, layouts and profiles are rejected.
This does not rewrite native symbols or waive original ownership checks.

Data/BSS mismatches, unknown dependencies or unplaced output require further
reconstruction or a separately reviewed tooling extension. They cannot be waived
as partial matches. Comparison units cannot share code with each other.

For a complete read-only pool emitted by two comparison fragments of the same
original file, one manifest can declare `"shared_rodata": {".rodata.hand":
"compare_player_set_mounted"}`. The owner comparison must independently emit
the identical named section, address and size, with the same file record,
category and compiler profile. Both native outputs must match the entire
original pool. This exception gives no code credit and cannot be used for
writable data, subsets, chains of owners or undeclared overlaps. Overlap with
linked units still requires explicit exact context.

Objdiff 3.8.3 computes instruction similarity. It does not accept this executable's
full symbol metadata or native linked addresses directly. The tool therefore
wraps complete, unchanged original and natively linked ranges in local diagnostic
objects, checks their bytes and symbols, and compares those with objdiff. Native
objects and instructions are never patched. The native link still resolves every
retained dependency, and full-function byte/address/size checks independently
determine exactness. Nonexact functions are capped at 99.99 in the exported
fuzzy field so an objdiff score of 100 cannot imply exact bytes; raw scores
remain in the receipt.
Raw object/diff files contain original bytes and stay ignored.

To promote a function, review behavior, types, boundaries and data ownership,
then configure a normal exact unit or fragment in `project.json`. Enable the
reviewed body for that build without enabling unfinished neighbors. Remove its
name from `comparison_functions`; if the comparison still emits it, add its
accepted unit to `context_units`. Remove an empty comparison registration.
Require the exact unit's entire allocated output and the whole rebuilt image to
match. Keep the remaining source measurable; do not discard an unfinished target
function or clip a constant pool to force promotion. No automatic promotion occurs
when a comparison reaches 100%.

## Registering the project

The project is registered at
<https://decomp.dev/lifewillbeokay/moh-rising-sun>.

Once a successful default-branch workflow has uploaded its report, a repository
admin can add the repository at <https://decomp.dev/manage/new>, naming the game
**Medal of Honor: Rising Sun** and platform **GameCube**. Repository creation and
report publication do not themselves register a project on decomp.dev. Its GitHub
app is optional for faster updates and PR comments; the site also polls reports.
