# Character and rendering helpers

The AI-assisted reconstructions here use GR8E69 Disc 1, revision 0. Class
and function names come from the ELF symbols. Descriptive fields, helper
types and fragment boundaries remain inferences. The working compiler is
ProDG 3.8.1 with the adjacent game profile, normally `-O2 -G0
-fno-exceptions -fno-implicit-templates`. The movie clock shares the
`-fno-strength-reduce` profile of `ea_avplayer_time`. These settings
reproduce the code without establishing a historical compiler release.

## Jaw motion

[`CJawController::Update`](../../src/scene/jaw_controller_update.cpp) at
`0x800d35e4` takes floating-point ticks. Its initial zero applies even on
the inactive path. An expired delay clears the delay flag for the next
update. An expired cycle restarts the motion, enters the special type 1
or type 4 interval, or reloads the inter-cycle delay. The two linear
segments feed the sine weighting before the final amplitude adjustment.

The [Frontline implementation by kyleckroeger and contributors, CC0-1.0](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game/jaw_controller.cpp)
corroborates the phase order, the 59.94 tick rate and the quarter turn.
GR8E69 uses `sinf` and a float argument in the update symbol. The original
literal pool at `0x802a1724` contains both a reciprocal tick rate and a
single angle scale. Using the project's fast-math profile across all three
contiguous jaw fragments reproduces both constants from division and
degree conversion. It also reproduces reuse of the first phase comparison
after the second comparison. The constructor, update and motion selector
match throughout `0x800d3588`–`0x800d3b5c` with that shared profile.
No filename survives for this group.

## Construction and ownership

| First address | Original operation | Evidence in the compiled function |
| --- | --- | --- |
| `0x8008ffb0` | Character task teardown | Destroys the parent observer at +24, releases the state at +16, then destroys the subject at +8 and the resource base. |
| `0x800c6ec4` | Sky box construction | Level resource 27 supplies a name in entry 1 and three position components in entries 2–4. A missing name enables clearing and emits a warning. Otherwise the mesh at +64 is loaded, fogging and lighting are disabled, and the shapes are clamped. The matrix starts at +96. |
| `0x800d3b5c`, `0x800d3bcc` | Animated player construction and destruction | The soldier base and its three table offsets agree with `SoldierConstruction.h`. The matrix check precedes clearing the player at +0x1610. The base destructor receives mode zero. |
| `0x8012ba60` | Camera copy | Copies four projection floats and three matrices. The fourth matrix only checks class initialization. Ten plane normals receive a fourth component of one. Two cache flags and the script pointer clear. The word at +348 remains untouched. |
| `0x8012ef30`, `0x80288d2c` | EAGL and base draw context teardown | The derived body first clears +564. Both release 13 bins at +288 in reverse order with 20-byte queue and 96-byte command strides. `DrawContextQueues.h` shares the same declarations with the draw, command, initialization and shutdown fragments. |
| `0x801502d4` | Bullet shape name conversion | The file-local helper replaces four bytes beginning at the final period with `.gsh`. Longer suffixes keep their remaining bytes. The local period byte belongs to `bulletfactory.cpp`. |
| `0x8017201c` | `ParticleTweaker::SelectSystems` | The entire target is a return. The return type is inferred. |
| `0x8019f780` | Animated mesh teardown | The same loader pair used by the static mesh destructor begins at +40 in each non-null frame. Frame storage and the pointer array are released before the base destructor. |
| `0x802793f0`, `0x8027c918`, `0x8029304c` | Scene visitor, EALA resource and animation base destructors | Each restores its table and tests the low mode bit before freeing the object. |
| `0x80279984` | Mesh particle copy | The four vector copies set their fourth words to one. The two colors retain all four components. The final four floats copy individually. |
| `0x8027dd04`, `0x80283718` | Skeleton partition and animation definition destructors | Reuse the existing resource pointer destructor at +0 in a partition and at +80, +76 and +72 in a definition. |
| `0x80283808` | Static mesh slot access | A negative tag yields null. All other tags return the storage at +4. |
| `0x80291b9c` | RCMP movie timer update | The same tick accumulator as `SetSpeed` adds the delta directly at 4096 or scales the 64-bit product by shifting right 12. |
| `0x80292318` | GC buffer sized delete | Forwards the address and allocation size through `EAGLInternal::EAGLFree`. |

The scene visitor and animated mesh units also verify their 32-byte and
96-byte class tables respectively. The character task destructor refers
to the original primary and secondary tables at `0x802e3f38` and
`0x802e3f10`. The two-table layout remains external. The header's
`#pragma interface` is scoped to that fragment because enabling it globally
changes the weak-pointer definitions emitted for the task constructor.
The other standalone destructor declarations retain the existing inline
bodies for callers. Only verified function bytes count toward code progress.

[`tests/test_animation_render_tails.py`](../../tests/test_animation_render_tails.py)
runs the original routines and isolated native builds under Unicorn. It checks
the two sky box paths, cache initialization, timer carry and speed changes,
jaw phase boundaries, resource reference counts, virtual adjustments and
release order. External calls use stubs. These checks do not run a live scene
or verify a complete executable.
