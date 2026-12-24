# Executable code map

The [decomp.dev treemap](https://decomp.dev/lifewillbeokay/moh-rising-sun)
includes the unfinished executable as grey boxes. Click a box to inspect its
function ranges. This inventory helps choose work; it is not reconstructed source
or an accepted linker split. Existing matched source units remain separate green
boxes, so a grey file group contains only that file's still-unmatched ranges.

At the initial 10.000995% snapshot, the map replaced the single remaining-code placeholder with **725 units**:

| Group | Grey boxes | Function-symbol records | Executable bytes |
| --- | ---: | ---: | ---: |
| Named file groups | 583 | 6,752 | 1,795,248 |
| Functions with unknown file ownership | 138 | 2,062 | 433,536 |
| Shared entry-point groups | 2 | 36 | 152 |
| Unidentified code or padding | 2 | — | 13,868 |
| Total unfinished | 725 | 8,850 | 2,242,804 |

Together with the 209 accepted source units/fragments (249,228 bytes), this covers
all 2,492,032 executable bytes exactly once. Matching progress at that snapshot was 10.000995%.
The original's 9,883 function-symbol records are accounted for by 1,033 accepted
records and 8,850 unfinished records. These are symbol counts, not a claim that
there are 9,883 independent function bodies.

The VM and DVD batch added source for the last fourteen previously
unmeasured, sized function ranges. Thirteen joined the verified image
at that checkpoint, when the 9,849 nonoverlapping sized ranges split into
9,395 exact matches and 454 partials. The last of the fourteen,
[VM vector restoration](research/library-restoration.md#exception-vectors-and-page-tables),
has since matched and linked.

The [skin matrix work](Progress.md#skin-matrix-assembly) accounts for two
regions without sized symbols. The [SN reconstruction](Progress.md#sn-runtime-assembly)
verifies the full 872-byte startup prefix and 12,096-byte runtime
window. It credits 860 startup and 12,052 runtime
instruction bytes. The 12 bytes of startup constants and 32 bytes of
vector tails remain visible without code credit. The runtime total
includes 244 bytes of [compiled C](Progress.md#unsized-runtime-c-helper).
The linker generates the remaining 12 bytes by aligning the monitor
and file server to 16 bytes. The map groups these two inferred boundaries
under `Linker alignment/.text` and gives them no code credit.

The [verified snapshot](../progress/GR8E69.snapshot.json) records the
latest accepted units and remaining groups. Grey groups can shrink, split
or disappear as source is accepted.
See the [reuse index](ReuseMap.md) for ways to turn
this coverage map into productive work, and the [dependency map](Dependencies.md)
for shared helpers ranked by their unfinished callers.

## Evidence and uncertainty

`tools/code_map.py` reads the hash-pinned original through the existing ELF
reader. It uses only allocated executable sections, file records, compiler
markers and sized function symbols. Original bytes, data symbols, complete debug
information and historical workstation paths are not published. The selected
inventory is stored in the public verification snapshot's `code_map` field.

- **`Unmatched files/… [local symbols only]`** groups local function symbols under
  their preceding `STT_FILE` record. It makes no claim about nearby globals.
- **`Unmatched files/… [inferred file group]`** also includes globals that fall
  wholly between `gcc2_compiled.` markers in two immediately adjacent file records.
  Local functions must agree with the interval; conflicting local evidence or
  overlapping marker intervals disables inference. The snapshot preserves the
  marker interval and each function's evidence type. Missing-marker files are
  never skipped over, and the last marker is never extended to the section end.
- **`Unknown file/…`** groups consecutive function ranges by address when there is
  insufficient file evidence. Its boundaries are for navigation, not a proposed
  original translation unit. Do not assign ownership from a function's spelling
  alone or attach all global symbols to the final file record.
- **`Shared entry points/…`** groups overlapping function symbols into
  one range until the entire group is verified. The two original GCC
  register groups now belong to the [restored EABI unit](Libgcc.md#shared-eabi-register-routines).
  The unit manifest preserves all 36 symbols. Their two owners cover
  76 bytes each.
- **`Unidentified code or padding/…`** covers two gaps across `.init` and `.text`
  that have no sized function symbol or verified source. Their bytes stay
  in the denominator. The snapshot and the report's section items give
  their address ranges.

Repeated file basenames have a file-record ordinal to keep their groups distinct.
No unfinished group receives a fabricated `source_path`, source credit, inferred
prototype, class layout or claim of a complete original source-file boundary.

## Starting points

For example, the inferred `player.cpp` and `collision.cpp` groups collect
unfinished functions by address. Use the [verified snapshot](../progress/GR8E69.snapshot.json)
to check which ranges remain. The grouping does not establish difficulty
or guarantee that any one function can be built independently.

Coordinate a unit or function in an issue before beginning. Treat the map as an
index into the pinned executable and review the actual instructions and symbol
evidence before creating a source manifest. New matching credit still requires
the full-image verification described in [Progress.md](Progress.md).

## Updating and validating the map

`python3 tools/progress_report.py --capture` regenerates the map from the pinned
original after a fresh source build. It removes accepted source coverage, unions
overlapping function ranges, and retains all remaining bytes. The public exporter
checks accepted plus unfinished ranges against the pinned section addresses and
sizes, rejecting missing bytes, overlaps, out-of-section ranges and invalid shared
entry-point evidence. CI can perform these checks without the original game.

Mapping changes alone must not change the matched-byte numerator or executable
denominator. The tests include missing file markers, conflicting ownership,
out-of-order marker intervals, shared entry points, repeated file names, corrupted
coverage and source/map overlaps. Original-dependent tests and a full source
rebuild remain part of local verification; public CI validates the captured map.

## Boundaries without a complete function inventory

[Local checks](../tests/test_executable_boundaries.py) compare the pinned
`MOH3RDVD.ELF`, `MOH3RDC.ELF` and `STUBRDVD.ELF`. The first is the target.
The others supply independent address and layout evidence. The observations
below guide verification. Only a verified source build earns linked credit.

- In all three programs, `__init_vm` and `__premain` are global, unsized,
  untyped labels on the same return instruction just before the 36-byte
  `__init_hardware`. The two game programs put that return at
  `0x80035664`, the stub at `0x80500364`. An isolated ProDG 3.8.1 C and
  C++ experiment with an empty definition in `.init` and a compiler
  alias produced one matching four-byte body. The definition becomes a
  sized function in the new ELF. The original does not identify a primary
  name or a source prototype.
- The [three-layout comparison](research/sn-runtime-layout.md) accounts for every changed
  address pair and direct branch across both unsized ranges. The 12,096-byte window at `0x801ad06c` contains 66 labels. Cutting it at
  every label would miss interior targets. For instance eight direct calls
  target `0x801ad070`, four bytes into that window. There is a zero word
  between the preceding return and this 16-byte-aligned entry. The other
  game program has the same four-byte gap, while the stub has eight bytes.
  All three have eight zero bytes between a return and the aligned
  `snFileserver` label. The target's 12 zero bytes are candidates for
  alignment, pending independent evidence of their origin.
- The two unsized skinning entries in the game executables move by
  `0x5320`. Comparing the 216-byte window at `0x801eb800` finds a
  one-byte difference. The `lis` and `addi` pair at offset `+0x48` resolves
  to `skin_constants` at `0x802d2e38` in the target and `0x802cb638` in the
  other game executable. This change accounts for the differing byte. Both
  tables start with the same FIFO address and two command words. The 684
  bytes at `0x801eb9ec` are identical.
  Both windows exactly fill gaps between sized functions. In both binaries
  the direct branches into the first window are calls from the two
  [skin lighting blocks](Rendering.md#single-draw-particle-and-skin-dispatch)
  at offset `+0x30`. The only direct branch into the second window is the
  call at `+0x58` in the first. A conditional branch inside the second
  window skips the return at `+0x1bc` and reaches the alternate path at
  `+0x1c0`. That path returns at `+0x2a8`. A static branch scan cannot rule
  out indirect entries. The [synthetic uploads](Rendering.md#skin-matrix-generation-evidence)
  exercise both paths. The two native assembly sections match both
  layouts and preserve the original zero-sized labels.
- In each of the three executables the 18 entries in each register helper
  family advance by four bytes and shrink by four bytes per entry. The
  addresses and sizes all give the same end within each family. The [verified GCC helpers](Libgcc.md#shared-eabi-register-routines)
  preserve all 36 entries and count each 76-byte interval once.

Run the checks locally with
`python3 -m unittest discover -s tests -p test_executable_boundaries.py -v`.
