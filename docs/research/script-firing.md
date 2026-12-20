# Script gun and turret firing

These AI-assisted reconstructions use the GR8E69 executable, its symbols and the existing Rising Sun matrix, script, projectile and sound declarations. The Frontline camera routine suggested the meaning of the return value. The projection, clip mask and context writes follow the Rising Sun instructions.

| GR8E69 entry | Original bytes | ProDG 3.8.1 bytes | Native objdiff |
| --- | ---: | ---: | ---: |
| `CCamera::IsPointVisible` at `0x8012c5b0` | 440 | 440 | 97.61% |
| `BIFunc_FireAllGuns` at `0x8010daac` | 2,888 | 2,892 | 97.48% |
| `BIFunc_FireAllTurret01s` at `0x8010e5f4` | 2,964 | 2,988 | 94.41% |

All three remain comparison-only. The camera still differs in register selection, ordering of stores and the final flag test. The larger routines differ in stack layout, register allocation and scheduling around vector temporaries and branches. Their constant sections match at `0x802a76b4`, `0x802a5cbc` and `0x802a5cd4` respectively.

## Evidence and limits

- The camera checks its cached matrix flag at `+0x15c` before multiplying by the matrix at `+0x110`. Each axis has two clip bits for exceeding positive or negative absolute projected w. The routine writes the six bits at context offset `+0x100` and clears all four screen bounds even for an invisible point.
- Negative object indices use the source object. Other indices select a hierarchy child. Both loops step by 80 bytes and select the ID at node offset 64. The gun ID is `0xe6e804d5` and the turret ID is `0x1e7e33c8`. Both skip the normal script stack adjustment when the fake-bullet roll exceeds the requested chance.
- The gun loop adds the magnitude of source velocity to bullet speed. The original also adds a velocity offset to uninitialized coordinates, which each matching node overwrites before use. A successful shot replaces the previous shot for sound positioning. Visible flashes can still be spawned when bullet allocation fails.
- The turret reads a float at weapon offset `0x5c` and passes it to `AdjustAim`. A moving player with flag `0x8000` can supply hierarchy velocity for leading the target. Restricted aim normalizes the direction and tests the horizontal angle. Unrestricted aim passes the full displacement.
- The code retains assumptions seen in the executable about valid mesh, weapon and target pointers. Missing data can leave position components undefined. The checks exercise valid inputs and deliberate allocation failures.

`tests/test_script_firing.py` compares the original and each isolated native build under Unicorn. It checks clip masks, cache refresh, boundary and negative w, both script stack paths, speed and sound values, collision exclusion, flash creation after a failed shot, child lookup, and forward, restricted and unrestricted turret fire. Factories, scene services, random results and selected math and matrix calls are stubbed. The checks do not exercise moving-target prediction or rendering in game.
