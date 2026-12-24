# Searching existing comparisons

Use [matching_lab.py](../tools/matching_lab.py) to inspect a partial and try
small source edits locally. Start with a verified checkout, the pinned
original, and the compiler and tools installed by the normal build.
Keep the accepted sources, headers and project manifests at their
snapshotted revisions so the examples describe the linked build.

```sh
python3 tools/matching_lab.py handler_mp_bot_menu
python3 tools/matching_lab.py VMRestoreVectors
python3 tools/matching_lab.py handler_mp_options_init --trials 12
python3 tools/matching_lab.py --addresses scratch/targets.json --trials 16
```

The lab selects the ProDG or CodeWarrior compiler from the shared comparison
profile and checks its executables against the snapshot. Both paths use the
SN linker. The VM example needs the GC 2.6 tools installed by the build.

Unit names accept the optional `compare_` prefix. The address file is a
JSON array of hex strings such as `["0x8018e228"]`. An address selects its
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
python3 tools/matching_lab.py script_alias_looping mix_update_entry --float-field volume --trials 12
```

On the post-97 source the paired-pointer pattern reproduced the manually
discovered `CCompartment::HideNodes` fix. In a separate sweep of the other
317 comparison units, no automatic edit recovered another whole function.
The slot pointer suggestion helped narrow the differences in
`CSoldierObject::SetCurrentWeapon`. The [linked version](../src/scene/SoldierSetCurrentWeapon.cpp)
uses a direct slot lookup and an explicit state validity flag.
A smaller raw byte difference in `GetJoyPadMask` lowered
objdiff similarity, so that suggestion was discarded.
