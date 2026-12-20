# Rechecking existing Frontline comparisons

The unchanged ProDG 3.8.1 profiles reproduced three more GR8E69 functions
and their complete allocated data. These 924 executable bytes were already
represented in the comparison inventory. Exact units replace the three
comparison manifests. At this stage four other functions remained guarded by
`DECOMP_COMPARE`, with original code retained in the verified image.

| Function | GR8E69 entry | Bytes | Earlier similarity | Result |
| --- | --- | ---: | ---: | --- |
| `BIFunc_SetAlarmOccupy` | `0x800d7f20` | 332 | 94.494% | Exact |
| `BIFunc_SetExpression` | `0x80110e60` | 348 | 82.425% | Exact |
| `CCDBVolBox(const CDBBox &)` | `0x8007576c` | 244 | 94.508% | Exact |
| `CCDBTriangle::TestCollision(CVolSphere ...)` | `0x80078198` | 388 | 71.423% | 97.61855% |
| `CCamera::Pitch` | `0x8012c188` | 264 | 85.364% | 98.09091% |
| `CCamera::Roll` | `0x8012c290` | 264 | 85.364% | 98.09091% |
| `CCamera::Yaw` | `0x8012c398` | 264 | 85.439% | 98.09091% |

## Source and target evidence

Codex assisted the adaptations and verification. The upstream game source
is kyleckroeger's CC0-1.0 Frontline project, pinned to
[`0c72cd69ec2edfdf286e1ebfe90cb466daaca801`](https://github.com/kyleckroeger/moh-frontline-decomp/tree/0c72cd69ec2edfdf286e1ebfe90cb466daaca801).
The [initial collision work](collision-batch.md) retains its earlier attribution.

- [Alarm occupancy](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game/alarm.cpp#L319-L338)
  suggested reading each argument relative to the stack top. The Rising Sun
  iterator and integer occupancy test remain intact.
- [Expression blending](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game/bsbifunc.cpp#L4674-L4703)
  supplied the assignment order for the inline blend helper. The wrapper
  preserves Rising Sun's script stack adjustment and result. The eight-byte
  pool of `0.0f` and `0.25f` verifies at `0x802a5dac`.
- [Box setup and sphere tests](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game/cdbgeom.cpp)
  guided the use of the existing setters and sphere-center copies. In Rising
  Sun the box constructor halves all three dimensions, including the height
  passed to `SetHeight`. Its `1.0f` and `0.5f` constants verify at `0x8029af14`.
  The triangle test reads the sphere center by value both before and after
  the nearest-point call. It preserves the target's negative-separation
  comparison. The remaining 19 differing bytes come from scheduling a
  temporary vector's fourth-word store among the contact writes.
- [Frontline's camera wrappers](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game/camera.cpp#L238-L254)
  call axis-specific matrix methods. The Rising Sun [camera source](../Camera.md#camera-axis-rotations)
  continues to use its own position-preserving sequence and negative angle.
  This pass left six differing bytes per method. A subsequent native check
  verified all three methods after constructing the axis as a local temporary
  in the camera helper.

The display helpers and RCMP chunk reader remain unchanged. Direct display
duration literals introduced four trailing bytes at the next constant pool.
The chunk reader still loads allocation context inside the loop where the
target hoists two address calculations.

## Verification

Run `python3 tools/reconstruct.py` and `python3 tools/comparisons.py` with the
pinned game. The isolated PowerPC checks use the optional Unicorn dependency.
`tests/test_collision_batch.py` covers 2,000 generated and 36 boundary cases
for each changed collision function. `tests/test_shortlist_partials.py` covers
24 expression transitions, `tests/test_alarms_and_messages.py` exercises
occupancy changes and `tests/test_draw_context_matrices.py` checks all three
axes with the matrix class initialized and uninitialized. The fixtures
control external calls. In-game behavior remains untested.
