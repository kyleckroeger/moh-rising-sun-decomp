# Build and verification

Follow the [local setup commands](../README.md#local-setup) to check the build
against your own copy of the game. To inspect a published result without a disc
or compiler, run `python3 tools/progress_report.py` from the repository root.
It verifies the [committed snapshot](../progress/GR8E69.snapshot.json) against
the checkout and writes `build/progress/report.json`.

## Check the input

Use an uncompressed NKit v01 image of US GameCube Disc 1 (`GR8E69`, revision 0).
`tools/import_disc.py` checks for disc number 0 before reading the filesystem
table. Disc 2, compressed images, CISO files and other revisions are unsupported.

The [disc comparison](initial-audit.md#disc-comparison) confirmed that both
discs contain byte-identical copies of `MOH3RDVD.ELF`. Building from Disc 1
covers the shared code. You need Disc 2 to access its exclusive content or
test a disc change.

The importer checks the size, SHA-1, and SHA-256 of all four executables against
[target.json](../config/GR8E69/target.json) before writing them to
`orig/GR8E69/`. Those checks cover the executables only. The [initial audit](initial-audit.md)
explains the choice of `MOH3RDVD.ELF`, the separate boot DOL, and the limits of
the available symbols and debug information.

## Read the results

The baseline, reconstruction, and comparison scripts each recreate their own
output directory. Keep experiments in `scratch/`. Git ignores `orig/`, `build/`,
and `scratch/`.

| Step | What to look for | Local output |
| --- | --- | --- |
| `baseline.py` | `Baseline verified` confirms that relinking original objects reproduces the reference DOL. This earns zero source credit. | `build/baseline/report.json` and `relinked.dol` |
| `reconstruct.py` | `Complete image identical` confirms that the [accepted source](../config/GR8E69/project.json) and remaining original data reproduce the entire reference, including its header. | `build/reconstruction/report.json`, `rebuilt.dol`, and per-unit files in `units/` |
| `comparisons.py` | Each [registered comparison](../config/GR8E69/comparisons.json) reports its status, instruction similarity, and differing bytes. Partial matches can pass this step. | Native objects, logs, and objdiff results in `build/comparisons/` |

The rebuild assembles [standalone data](InitializedData.md) with the
same pinned GNU binutils used for the image link. Artifacts live in
`build/reconstruction/data/<group>/`. The public progress command
prints the initialized byte count separately from executable coverage.

The [comparison registry](../config/GR8E69/comparisons.json) is now empty.
In this state `comparisons.py` writes a report with no comparison units.
The [section accounting](Progress.md#executable-section-accounting) explains
the small difference between linked instruction bytes and executable section size.

The reference is a DOL derived from the ELF. The verifier also checks allocated
ELF bytes, the entry point, and BSS against the load layout. Rebuilding the
original ELF debug tables, replacing the disc's boot program, and testing the
game on a console or emulator are outside this check.

Some tests compare isolated PowerPC functions using the optional Python package
`unicorn` (tested with 2.1.4). Install it in your test environment and run the
suite after generating the native outputs. The [explosion and grenade tests](research/explosion-grenade-updates.md)
show how these checks handle external calls.

For source, header, configuration, or build-tool changes, follow the
[snapshot refresh steps](Progress.md#verification-boundary) after verification.
Documentation changes leave the snapshot alone.

## Inspect the executable

Run these optional commands from the repository root after importing the disc.

```sh
python3 tools/audit.py
python3 tools/dependencies.py
```

- `build/audit/summary.json`, `symbols.json`, and `dwarf.txt` contain section
  statistics, the symbol inventory, and the local debug dump.
- `build/audit/elf-config/` contains experimental dtk split suggestions. Symbol
  ordering causes warnings, so check file ownership independently.
- `build/audit/dependencies.json` ranks [shared helpers](Dependencies.md) by
  the number of distinct unfinished callers.

## Tools and compiler profiles

The scripts verify downloads against SHA-256 hashes in
[toolchain.json](../tools/toolchain.json) and [compilers.json](../tools/compilers.json).
They put [decomp-toolkit](https://github.com/encounter/decomp-toolkit),
[gc-wii-binutils](https://github.com/encounter/gc-wii-binutils), and
[objdiff](https://github.com/encounter/objdiff) in `build/tools/`. Compilers and
[wibo](https://github.com/decompals/wibo) go in `build/compiler/`. To fetch just
dtk and binutils ahead of time, run `python3 tools/setup.py`.

The directory layout follows [dtk-template](https://github.com/encounter/dtk-template).
Each unit's manifest records its working compiler settings. For example,
[MathFun](MathFun.md) uses ProDG 3.8.1, [script handlers](Script.md) use ProDG
3.9.3, and [Dolphin SDK](Dolphin.md) units use CodeWarrior. A byte match alone
cannot identify the original compiler release. See the individual notes for
[Lua](Lua.md), [Newlib](Newlib.md), and [GCC runtime helpers](Libgcc.md) for
library-specific flags and source provenance.

## Stack frames with unknown locals

Five functions reserve stack space that the surviving instructions never
access as local variables. The entry store updates `r1` and writes the
incoming stack pointer to the new frame. The return path restores `r1`
by the same amount. The three calls to `WaitScreen` in each pause callback
also expose that frame to a callee.

| Function | Frame bytes | Bytes outside the linkage area |
| --- | ---: | ---: |
| [CCompartment::DrawShadows](Geometry.md#empty-compartment-shadow-pass) | 56 | 48 |
| [ShrinkAreaMesh](research/base-destructors.md#empty-callbacks) | 224 | 216 |
| [CAILaggedVector::Update](Behaviors.md#movement-comparisons) | 72 | 64 |
| [CPauseMenu::PlayHistoricalMovie](research/frontend-mp-options.md#pause-movie-callbacks) | 336 | 328 |
| [CPauseMenu::PlayLettersMovie](research/frontend-mp-options.md#pause-movie-callbacks) | 336 | 328 |

The C++ declarations use uninitialized byte storage for the entire
interval outside the eight-byte linkage area, including any alignment
space. The frame sizes come from the executable. The number, types and
purpose of the original locals are unknown. The byte array is a storage
model. ProDG 3.8.1 retains it under the existing unit profiles. Removing
it loses the backchain write in the leaf functions and reduces both
pause callbacks to eight-byte frames.

The PowerPC tests check the saved stack pointers and untouched bytes or
the complete store trace. They also check the three calls in each movie
callback with a stubbed `WaitScreen`. The companion `MOH3RDC.ELF` has
the same frame sizes for the four methods. We found no corresponding
`ShrinkAreaMesh` symbol there.
