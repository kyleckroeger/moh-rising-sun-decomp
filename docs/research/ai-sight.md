# Soldier sight, tank status and weapon aim

AI-assisted reconstruction against the GR8E69 executable. The class views in
[AITargeting.h](../../include/game/AITargeting.h) and
[AIBehavior.h](../../include/game/AIBehavior.h) describe the observed offsets.
The symbol names and call sites identify methods. Local names and the high-level
control flow are inferred. The evidence here concerns Rising Sun. The existing
[Frontline research](../Targeting.md) supplied context for the AI views.

## Sight and movement

At `0x800de158` the soldier tries the alternate eye at `+0xdc0` if `+0xdb8`
is set. A successful test skips the ordinary check. Failure delegates to the
other overload with the original target pointer. Both soldier and tank look
queries take the front vector and position from the scene object's look matrix.
The tank's scene pointer is at `+0x7a0`.

`FindRunAwayPoint` at `0x800dcb14` rejects a source outside the scene, then
requires the source distance plus `0.01f` to be strictly below the requested
distance. When the greedy search returns a node, its furthest vertex is biased
toward the centroid by `0.01f`.

## Tank status

The two functions at `0x800de63c` and `0x800de6ec` both publish selectors
0, 2 and 3. The first also writes 1, 4 and 6. Health uses a single-precision
ratio times 15 and a double-precision addition of `0.999` before truncation.
The first scale at `0x802a2bbc` precedes the aligned pool at `0x802a2bc0`.
The separate four-byte constant keeps both original addresses and makes no
claim about the original source's section boundaries.

## Aim

The three Lua callbacks and their registration start at `0x800e25c8`.
Begin and activate set bit `0x02` at AI offset `+0x5e8`. Weapon type 1
enables the prop modifier. The other weapons use the animated object's
virtual modifier. Stop disables both modifiers and leaves the status bit alone.

`AdjustAimPosition` at `0x800ee26c` delegates selectors 4 and 6 to the sniper
and bazooka routines, respectively. Selector 7 leaves the point alone.
Selector 21 adds 1.2 to height, then adds another 1.2 for a crouched AI.
The other arms add 1 and subtract 0.8 for a crouched AI. Separate arms
preserve the compiler's target-copy temporaries. The selected spelling of
case 0 is one equivalent way to express the default path.

`TestGrenadeShot` at `0x800ee018` uses the horizontal distance to the
modified target. It rejects distances below 10 or heights above its scaled
slope. The first line test ends at a rotated midpoint. A clear first segment
enables a second test to the target. Either obstruction returns `-1.0f`.
The success path caps the error parameter at 2, applies signed random variation
and scales the result by 600. The incoming float is unused. The physical units
of the result are unresolved.

[Isolated Unicorn checks](../../tests/test_ai_sight.py) exercise the original
and the native code with stubbed external calls. They do not simulate a level.
