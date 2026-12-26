# Card and language screen source matches

These GR8E69 functions now match using the compiler profiles and original
storage scopes from the [save flow](save-flow.md) and
[popup](save-popups.md) comparisons. The tables in those notes record the
earlier measurements.

| Source unit | Functions | Code bytes |
| --- | ---: | ---: |
| [mc_startup](../../src/save/mc_startup.cpp) | 1 | 484 |
| [mc_save_load](../../src/save/mc_save_load.cpp) | 2 | 808 |
| [mcgc_operations](../../src/save/mcgc_operations.cpp) | 13 | 4,132 |
| [frontend_SaveGameLanguageScreen](../../src/frontend/SaveGameLanguageScreen.cpp) | 1 | 632 |

## Evidence

- The startup language switch explicitly tests code 0 and shares the
  fallback mapping for unknown codes. The language screen separately scans
  five button hashes for selection and refresh. The original selection path
  assumes a recognized button. There is no additional bounds check at the
  indexed read of the language table.
- Save and load each issue a request and poll in a nested loop. State 4
  reissues the request, state 2 exits and other states wait. The original
  save result distinguishes cancellation, failure and successful completion
  with or without writing.
- The GameCube polling code handles TRC messages before other dispatch
  branches. Startup distinguishes a result of 26, which calls
  `OSResetSystem`. The display routine clears the condition register's
  floating-argument flag before calling `memset` on four choice pointers.
  The scoped variadic call view follows the same convention as
  [FengImage.h](../../include/game/FengImage.h).
- Device cache setup copies up to 63 wide characters and replaces U+00A0
  with a space. The member at offset `0x10` occupies 128 bytes before
  the block counts at `0x90`. The union in
  [MemoryCardDevice.h](../../include/game/MemoryCardDevice.h) preserves
  the existing byte view while exposing the observed 16-bit array.
  Cache checks keep status 2, 3 and 4 separate and suppress the TRC
  display for code 11.

## Verification

Each native fragment and its complete constant pool match the pinned image.
The [card](../../tests/test_save_flow.py) and
[language screen](../../tests/test_save_popups.py) tests now select the
source-built units. These isolated PowerPC tests use stubbed timing,
audio, UI and card services. They do not verify gameplay or actual card I/O.
