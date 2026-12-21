# Particle manager and common constructors

AI-assisted reconstruction from GR8E69 Disc 1, revision 0, using the existing ProDG 3.8.1 profile. The original virtual tables, parameter encodings and access widths give the interfaces. Field names, return type spellings and enum labels are inferred.

## Base interface

The constructor at `0x80066438` matches with eight zero-initialized words following the observer prefix. The same stores appear in the glare constructor. [MovingNodeStorage.h](../../include/game/MovingNodeStorage.h) groups them in a scoped base view. It occupies 32 bytes past the established 24-byte prefix, adds no virtual slots and contributes no independent runtime symbols. The historical owner of these words remains unknown. Making the inline scene-node destructor visible before the derived declarations preserves the observer cleanup and its table change.

All 21 default handlers from `0x800664c4` up to `0x80066544` return immediately, with a zero result for the queries and casts. The class table distinguishes the two inherited overrides from the particle-specific slots.

## Manager

- The constructor is empty. Init tests the file-local word `s_bSingletonInitialized` against one, sets it before initializing the procedural system, and calls the empty file-local DisplaySizes function. Reset delegates to ResetSystem and returns one.
- InitDefs enumerates level resources of type 18, then 19. It allocates a 20-byte procedural or 16-byte mesh definition, runs its virtual initialization and looks up its CRC. The map retains the first definition for each key. A duplicate receives a virtual deleting destructor call. The allocation labels at `0x80299f84` and `0x80299fb0` and their native alignment are verified with the code.
- DeInitDefs shuts down the mesh system before deleting definitions, nulling their values and clearing the map.
- The CRC factory first checks for a map entry. For selector zero it tries the procedural factory when the definition supports it, then the mesh factory if the result is still null and the definition supports meshes. Values one and two request one factory directly. Three and unknown values create nothing.
- The trigger overload substitutes GetChildType for a zero CRC. It calls the CRC overload with scene insertion disabled, applies the trigger matrix through virtual slot 71 and optionally adds the resulting system to the scene. Reusing a pointer to the local matrix across initialization and both calls preserves the original lifetime.

[PowerPC tests](../../tests/test_geometry_effects.py) compare the original and rebuilt functions with synthetic tree nodes, definitions and trigger transforms. They exercise duplicate resources, missing keys, fallback, explicit selectors and the ordering of transforms and insertion. The existing mesh-particle lifetime fixture also exercises the promoted base constructor.
