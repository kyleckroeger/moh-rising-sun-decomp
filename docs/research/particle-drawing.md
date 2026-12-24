# Procedural particle bounds and drawing

The later [scene and collision follow-up](scene-partials.md) matches `CParticleSystem::UpdateBoundingBox` and
`CParticleSystem::Render`.
Measurements below are those of the original batch.

Codex reconstructed the GR8E69 Disc 1 revision 0 game functions with AI assistance. The particle views in [ParticleRecipes.md](../ParticleRecipes.md) supply the recipe getters, flag ordering and the 400-byte pool stride. The camera slots at table offsets 168, 184, 192 and 200 return position, right, forward and up. The distinction between the observed virtual table offsets and the inferred helper names matters for the checks below.

| Function | Target | Original bytes | Native bytes | Objdiff | Differing bytes |
| --- | --- | ---: | ---: | ---: | ---: |
| GXLoadPosMtxImm | 0x80248b30 | 80 | 80 | Exact SDK fragment | 0 |
| CDrawContext::GetFogValue | 0x8012e8d8 | 124 | 120 | 96.451614% | 62 |
| CParticleSystem::UpdateBoundingBox | 0x8005ea80 | 3,504 | 3,540 | 90.61758% | 2,749 |
| CParticleSystem::Render | 0x8005f8d8 | 6,084 | 6,116 | 70.53123% | 4,941 |

The SDK fragment enters the verified image. The three game functions in the table use the shared ProDG 3.8.1 profiles from the corresponding draw context and particle draw units. Their original instructions stay in the verified image. The counts compare byte positions, so a single omitted instruction can shift many subsequent bytes.

## SDK upload

[GXTransform.c in dolsdk2004](https://github.com/doldecomp/dolsdk2004/blob/2328b4164b1a98422a2255d83ce9a5a7548990cc/src/gx/GXTransform.c#L138) supplies both the C routine and its original hardware-specific paired-single helper. The adaptation uses the SDK's six symbolic float temporaries. The older compiler takes GQR0 as the numeric index 0 in the helper. The compiler chooses the register assignments and inlines the paired loads and stores into the C FIFO write sequence. The [later GX restoration](../Dolphin.md#projection-matrix-and-light-transfers) shares the position and texture upload helper as an explicit inline, eliminating its unused private copy. No register fixing or instruction patching is used. The verified build uses the standard GC/1.2.5n profile. See the [SDK notice](../../src/dolphin/NOTICE) and [file provenance](../../config/GR8E69/dolphin-source.json). The original compiler version and debug configuration remain unverified.

## Game functions

The draw context reads the fog pointer at +0xd8. Mode 1 at fog offset +0x48 selects linear interpolation between the existing start and end fields. The lower and upper clamps retain the target's unordered-input behavior. [GetFogValue](../../src/camera/DrawContextFog.cpp) now matches all 124 code bytes and eight bytes of constants. Initializing the result directly and reusing the clamp bound for the final positive test reproduces the floating-point register choices.
The compiler now copies zero before the lower clamp and emits the original
124-byte length. The upper clamp and final comparison exchange f12
and f13 at +0x54, +0x58, +0x64 and +0x6c. These four differing bytes leave
the function at 99.354836% similarity with no linked credit.

The bounds routine adapts [Frontline's CC0 particle bounds](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game/particlesystem.cpp#L458) by kyleckroeger and contributors. Rising Sun uses its own getters, screen tick rate, clock and flag bit 0x20000000. The vectors at +0x40 and +0x50 store the final extents, +0x60 and +0x70 cache local bounds and +0x80 holds the center. Axis extrema follow v⋅t + a⋅t² over the lifetime. The moving pass checks a second set of extrema and adds the local bounds. All 28 constant bytes verify. Register allocation, stack temporaries and floating-point scheduling differ.

The renderer reads the same center and stores squared camera distance at +0x148. It uses three emission tick fields at +0x154 through +0x15c. Each emitted quad consumes eleven successive random values, including a rotation value even when rotation is disabled. The draft preserves the scale applied to alpha, the repeated last alpha endpoint, render-type blend selection and the four 32-byte slots in m_PVerts. The routine and the three getters after it are one unit, because their literals form one pool that ends at 0x80299cc0. Private state is bound to the original particlesystem.cpp file record. Member names and inline boundaries remain uncertain.

## Pool, timing and visibility

`InitClass` at 0x8005e89c links its 344 bytes in `particle_init_class`.
It stores the screen and scene, sets the ready flag, halves the screen dimensions,
builds 128 free links and initializes the textured drawing helper. Its literals
end at 0x80299c3c, inside an eight-byte alignment boundary. Stopping the pool
there would add padding over the first bounds literal. The allocation label, alignment and
conversion constant occupy 40 bytes at 0x80299c10. The half-scale float
has its own four-byte section at 0x80299c38. All 28 following bytes belong
to the independent bounds comparison. The two native builds reproduce the
full 72 bytes without overlap. The pool fixture checks all 128 links.
`DeActivate` and `Terminate` form linked context at the start of that comparison.
The verified code counts both once. `Create` and `BeginUpdate` are separate exact
ranges. The latter shares its literal pool with `Draw`. See [ParticleRecipes.md](../ParticleRecipes.md).

The linked visibility routine adapts [Frontline's CC0 visibility routine](https://github.com/kyleckroeger/moh-frontline-decomp/blob/0c72cd69ec2edfdf286e1ebfe90cb466daaca801/src/game/particlesystem_visible.cpp)
by kyleckroeger and contributors. GR8E69 tests bit 31, transforms the box
in place and uses six planes starting at camera offset 368. The renderer
computes camera distance separately. At 0x800621f0 the 848-byte function
and both constants match. Giving all four dot products an explicit running
sum reproduces the final loop's floating-point register allocation and
instruction order. The helper boundaries and temporary names are inferred.

## Checks

After building exact units and comparisons, run `python3 -m unittest discover -s tests -p test_particle_drawing.py -v` with Unicorn available. The tests compare the original and native PowerPC functions, including cached and moving bounds, fog clamping, throttled and inactive emission, rotation, the final seed and the sequence of quad FIFO writes. The render probes stub engine, device, rotation and GX calls and retain the original recipe getters. They supply explicit seed and matrix getter stubs so both builds receive the same values. The probes compare floating traces rounded to six decimal places. They do not exercise real graphics hardware, arbitrary recipe contents or gameplay.
