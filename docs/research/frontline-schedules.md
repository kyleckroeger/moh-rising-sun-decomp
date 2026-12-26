# Script schedules, player updates and game helpers

The later [scene and collision follow-up](scene-partials.md) matches `GetWorldLinearVelocity` and
`CCompartment::GetLocalBoundingVolume`.
Measurements below are those of the original batch.

These AI-assisted reconstructions use the [Frontline game sources](https://github.com/kyleckroeger/moh-frontline-decomp/tree/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game)
by kyleckroeger and contributors at revision `0c72cd69ec2edfdf286e1ebfe90cb466daaca801`.
See [licensing](../Licensing.md). Thanks to the contributors for sharing
the CC0 reconstruction. Symbols, field offsets, call targets, literal pools
and results below come from GR8E69 Disc 1 revision 0.

The [player notes](frontline-player.md) cover seven separate routines and
the outstanding `BeginUpdate` investigation. The [script notes](frontline-scripts.md)
cover the built-in functions and startup helpers. These sources use neighboring
ProDG 3.8.1 profiles. A successful profile does not identify the original
compiler release.

## The complete schedule interval

The 15 functions in [schedule.cpp](../../src/script/bsschedule.cpp) cover
1,304 bytes from `0x8011e588` up to `0x8011eaa0`. Eight functions had
direct Frontline leads. The remaining seven implement allocation, recycling,
initialization, registration and lookup for the same list.

The source adapts [Frontline's bsschedule.cpp](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game/bsschedule.cpp)
and [BSSchedule.h](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/include/game/BSSchedule.h).
The 28-byte scheduler has a callback at +12, a frame counter at +16, a
period at +20 and a live-record limit at +24. The field names are inferred.
The three file-local globals retain their original storage.

- Rising Sun loads resource 27, reads signed field 59 and uses a default
  capacity of 148 for nonpositive values. The size calculation and pointer
  walk both establish a **44-byte** record stride. Frontline allocates a
  fixed 4,096 bytes.
- Each record holds the script object, a copy of its identity at object
  offset +36, five callback arguments and the two list links at +28 and +32.
  A nonzero word at +36 causes removal after a successful check. The event
  number is the halfword at +40. These are runtime observations.
- Registering a second time updates the existing record in place. Insertion
  into an empty list links the record to itself. The last free record's
  previous link is left untouched by pool setup.
- Update saves the next link before calling out. An identity mismatch
  recycles a stale record without consuming a live callback slot. The
  iteration bound is the current list count, which may shrink. A delayed
  event uses timer replacement mode 1. Otherwise the event triggers directly.
- Shutdown splices the current ring into the free list and clears its head.
  The count is reset by initialization. End clears both pool pointers.

## Other verified functions

| Source or reference | GR8E69 behavior |
| --- | --- |
| `MathFun.cpp` | `MathFunNormalizeAngleNegativePiToPi` at `0x80133714` multiplies by a stored reciprocal, truncates turns, doubles the integer and multiplies by π. Negated bounds preserve the original unordered branches. Separate four-byte constants at `0x802a7c8c` and `0x802a7ca0` surround the conversion and angle pool. This completes the known MathFun interval. |
| `player_weapon_object.cpp` | `Shoot` loads the weapon at +0x2ec and converts the integer argument to float. The -1.0f argument follows the eight-byte conversion constant. |
| `sphere.cpp` | `Create` uses the original allocation label at `0x802a7ea8` and requests 32 bytes with flag 1024. The constructor sets the fourth center component to 1.0f. |
| `staticmesh.cpp` | The default constructor initializes six fields and installs the original table. Its shared definition also remains inline for existing direct callers. |
| `font.cpp` | `GetColor` extracts four big-endian channels from the handle word at offset 32. |
| `objcreate.cpp`, `Moh2.cpp` | The dummy accessors read a weak subject at +40 and return the address at +44. The moving node's default transform setter returns immediately. The original file ownership of these standalone entries remains uncertain. |
| RCMP | The empty system and video driver destructors perform native table setup and conditional delete. The system's complete 24-byte table verifies as data. The base draw completion method returns immediately. |
| `sound.cpp` | Binding the one-shot buffer and allocator before starting the asynchronous bank request reproduces all 244 code bytes and the 32-byte name template. This promotes the earlier [comparison](sound-controls.md). |

## Partial functions and checks

The `hierobject.cpp` lead for `GetWorldLinearVelocity` uses the transform
front vector multiplied by speed for unsigned path states above one. Otherwise
it copies velocity from +0x190. Its 168-byte native body scores 75.52%.
`CCompartment::GetLocalBoundingVolume` returns the detail volume for type 5
only when its database exists. All other values select the regular volume.
The 40-byte comparison against 44 target bytes scores 90%. Both comparisons
retain the original code in the verified image.

The [PowerPC checks](../../tests/test_frontline_schedules.py) cover allocation,
reregistration, pool exhaustion, delayed and immediate dispatch, stale records,
one-shot removal, velocity selection, volume selection and angle boundaries.
The level resource, allocation and event services use controlled callbacks.
The [collision tests](../../tests/test_collision_batch.py) cover the updated
[box contact dispatch](collision-batch.md). These checks do not run the game.
