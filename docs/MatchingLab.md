# Searching existing comparisons

Use [matching_lab.py](../tools/matching_lab.py) to inspect a registered
partial and try small source edits locally. All comparisons have now
matched and linked. To reproduce the HUD example below, use a separate
checkout at `4a0bd0b4`, the last revision with that partial. Follow its
[local setup](../README.md#local-setup) with the pinned original before
running the lab.

```sh
python3 tools/matching_lab.py hud_draw_hit
python3 tools/matching_lab.py hud_draw_hit --trials 12
python3 tools/matching_lab.py --addresses scratch/targets.json --trials 16
```

The lab selects the ProDG or CodeWarrior compiler from the shared comparison
profile and checks its executables against the snapshot. Both paths use the
SN linker.

Choose an entry from the [comparison list](../config/GR8E69/comparisons.json) at the revision under study.
Unit names accept the optional `compare_` prefix. The address file is a
JSON array of hex strings such as `["0x80176358"]`. An address selects its
whole comparison unit. An address owned only by linked context is rejected.
Without `--trials`, the command recompiles the current source once per unit
and retrieves examples. Add `--float-field volume` only after checking that
the member in each proposed edit actually has type `float`.

The report path is printed at the end. Read the JSON under
`scratch/matching/reports`. Each entry contains the original source path,
the native baseline, up to three related sources per unfinished function,
and any improvements as unified diffs against the same baseline.
The tool neither applies patches nor changes the snapshot.

## How to interpret a result

- The first mismatch offset and changed-word count use unmodified 32-bit
  PowerPC instructions. A length difference can shift everything that
  follows. An order difference means the same words with the same
  multiplicities. The operands label means primary opcodes agree. Neither
  establishes equivalent behavior.
- Retrieval looks for six-instruction opcode sequences near the mismatch
  and shared externals in the unit, with more weight on uncommon hits.
  The compiler family, version, flags and include search path must agree.
  An external may belong to another function in the same unit.
- The proposal patterns look for pointer access, local copies of selected
  floats, initialization order and single-use temporaries. They operate
  on text. Check scopes, pointer bounds, aliasing, type conversions,
  constructors and evaluation order before using an edit. Verify the
  behavior of callers across the other units that use the same source.
- Each trial uses the existing native compiler, assembler and linker.
  The ordinary comparison checks reject changed linked context, data or
  symbol inventory. Ranking preserves every already-exact comparison
  function. It then favors complete exact bytes, fewer differing words
  with a length penalty, and fewer differing bytes. This score can get
  worse or better independently of objdiff.
- Cached diagnostics are keyed by target, compiler and runner hashes,
  repository input hashes, resolved manifest and source. An input change
  conservatively invalidates all cached trials. The seed always rebuilds.
  A cached result is a search hint. Follow the [ordinary verification
  workflow](Progress.md) on reviewed source, including a fresh image
  check before reporting any linked gain.

## Register and scheduling differences in GR8E69

The probes at `0ff3d041` used the shared flags from each unit. Compiling the
same sources to assembly under ProDG 3.5, 3.5b140, 3.7, 3.8.1 and 3.9.3
reproduced the same instruction differences in each case. Only the
registered profile is used for verification.

- [Hit indicators](research/hud-drawing.md) need the high half of the
  multiplayer flag address before the index initialization and the high
  half of the floating zero address. Binding the flag to a pointer early
  can move the high half but also materialize the low half too soon.
  Preserve all four reads for each active triangle, including the one
  after the vertex callbacks.
- [Glare initialization](Rendering.md) needs the first zero in f11 and
  both cone comparisons against f13. With two literal end checks the
  first zero can use f0. Sharing the end value keeps it live across an
  absolute value calculation, giving the desired f11 early but also
  selecting f11 for the outer cone at +0xb0.
- [Retreat for health](Behaviors.md#movement-comparisons) needs r9 for
  the enemy pointer. Testing the enemy record's visibility flag as well
  produces r9 but adds a branch and memory access absent from the target.
  The original compares only the pointer before overwriting the condition.

All three comparisons subsequently matched and linked. The
retreat check groups the pointer and a null terminator in a local array.
The compiler selects r9 for its first element and removes the unused
second element. Glare uses a GNU C++ local register declaration for the
fade zero (fr11). This declaration contains no instruction template.
ProDG emits the entire function, including the comparisons. The register
name is target-specific. Neither reconstruction establishes the original
source spelling.

For the HUD, moving the zero used to clear the sprite fields into a
local before the direction loop changes a three-instruction rotation
into a swap at +0x30 and +0x3c. The number of unequal bytes drops from
ten to eight, but objdiff similarity falls from 98.29032% to 96.67742%.
The final match instead uses a discarded comparison of the multiplayer
flag with its Boolean conversion. ProDG moves the address setup before
the index initialization, then eliminates the comparison and the extra
load. See the [HUD compiler notes](research/hud-drawing.md#native-measurements).

## Calibration on the pre-97 checkout

The historical replay used `9ac9fe84` for sources and linked examples.
The later snapshot at `95629c46` identified 32 former partials in 28
comparison units (13,468 target bytes). Every starting compiled function
hash and address matched the older snapshot. The search had access to
8,566 older linked examples. Each unit stayed intact, including neighbors
outside the target list.

Two experimental strategies had a cap of 24 edits or three CPU seconds per
unit, allowing an in-flight compile to finish. Generic edits recovered no
complete functions in 165 attempts (61.72 CPU seconds). Adding local
lifetime and access edits recovered the 236-byte alias-looping query in 154
attempts (63.59 CPU seconds). An earlier exploratory pass also reproduced
the 328-byte bus update. The timed pass missed it. These are development
results for the experimental generators, not a comparison against human
reviewers. The shipped patterns are narrower. No original or reconstructed
machine code is needed in the public test fixtures.

To repeat the two positive cases with the current tool, use a separate
checkout at the older revision with its own local build inputs. Copy only
`tools/matching_lab.py` from this revision into that checkout and run

```sh
python3 tools/matching_lab.py script_alias_looping sound_cSoundBussMan --float-field volume --trials 12
```

On the post-97 source the paired-pointer pattern reproduced the manually
discovered `CCompartment::HideNodes` fix. In a separate sweep of the other
317 comparison units, no automatic edit recovered another whole function.
The slot pointer suggestion helped narrow the differences in
`CSoldierObject::SetCurrentWeapon`. The [linked version](../src/scene/SoldierSetCurrentWeapon.cpp)
uses a direct slot lookup and an explicit state validity flag.
A smaller raw byte difference in `GetJoyPadMask` lowered
objdiff similarity, so that suggestion was discarded.
