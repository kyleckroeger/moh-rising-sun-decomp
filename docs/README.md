# Rising Sun documentation

[Project overview](../README.md) · [Build and verification](Build.md) · [Initialized data](InitializedData.md) · [Contributing](../CONTRIBUTING.md) · [Licensing](Licensing.md)

Both US GameCube discs (`GR8E69`, revision 0) share the same main executable.
The [disc comparison](initial-audit.md#disc-comparison) shows which files
match and which content varies. Use [Disc 1 for local builds](Build.md#check-the-input).

## Find a function to work on

- Explore the [live map](https://decomp.dev/lifewillbeokay/moh-rising-sun)
  or browse the table below. All identified functions in the shared
  executable match. The [code inventory](Progress.md#executable-section-accounting)
  tracks embedded data and alignment separately. Look for inferred names, layouts,
  original data dependencies and behavior that still needs tests.
- Use the [dependency map](Dependencies.md) to find shared helpers, or the
  [reuse index](ReuseMap.md) to see which libraries and related games have
  useful reference code.
- Check the [initial executable audit](initial-audit.md) for symbol and debug
  coverage. The [progress guide](Progress.md) explains how to measure
  partial source, verify a match, and link a function into the build.

## Game systems

| Area | Source | Notes |
| --- | --- | --- |
| Level and scene | [game](../src/game/), [scene](../src/scene/) | [Loading and shutdown](GameLoop.md), [scene nodes](SceneNode.md), [sweeps and constraints](research/scene-constraints.md), [level setup](research/level-setup.md), [scene objects](SceneObjects.md), [triggers](TriggerObject.md) |
| Scripting | [script](../src/script/) | [Opcode handlers and built-in functions](Script.md), [objectives](Objectives.md) |
| AI and navigation | [ai](../src/ai/), [pathfinding](../src/pathfinding/) | [Behaviors](Behaviors.md), [targeting](Targeting.md), [mounted guns and threats](research/mounted-ai.md), [paths and splines](Paths.md) |
| Player and camera | [player](../src/player/), [camera](../src/camera/) | [Player object](PlayerObject.md), [lifetime and pickups](research/player-lifecycle.md), [frame update](research/player-begin-update.md), [target detection](research/player-detect-targets.md), [projection and transforms](Camera.md), [camera shake](CameraShake.md) |
| Combat | [weapons](../src/weapons/), [bullets](../src/bullets/) | [Weapons](Weapons.md), [bullets](Bullets.md), [explosions and grenades](research/explosion-grenade-updates.md) |
| Audio | [sound](../src/sound/) | [Sound events](Sound.md), [scheduling](research/audio-scheduling.md), [controls](research/sound-controls.md), [banks and mixer filters](research/ea-audio-service.md) |
| HUD | [ui](../src/ui/) | [Initialization and drawing](research/hud-drawing.md) |
| Menus and settings | [frontend](../src/frontend/) | [Front end](Frontend.md), [handler destructors](research/menu-destructors.md), [bot setup](research/frontend-mp-bots.md), [screens and co-op](research/frontend-screens.md), [controller options](research/frontend-options-handlers.md), [co-op profiles](research/frontend-profile-handlers.md), [string hashing](FEHash.md), [packages](research/feng-packages.md) |
| Saves | [save](../src/save/), [memorycard](../src/memorycard/) | [Save flow](research/save-flow.md), [memory-card devices](research/broad-source-sweep.md#memory-card-devices), [card interface](research/card-interface-lifecycle.md) |

## Engine and libraries

| Area | Source | Notes |
| --- | --- | --- |
| EAGL | [eagl](../src/eagl/), [eagl_anim](../src/eagl_anim/), [eagl_loading](../src/eagl_loading/) | [Rendering](Rendering.md), [animation](Animation.md), [symbol pools and loading](Loading.md) |
| Characters | [eala](../src/eala/) | [Meshes](research/character-mesh.md), [animation memory pools](research/animation-allocator.md) |
| Lighting and effects | [lighting](../src/lighting/), [particles](../src/particles/), [animshape](../src/animshape/) | [Light volumes](LightVolumes.md), [particle recipes](ParticleRecipes.md), [particle drawing](research/particle-drawing.md), [animated textures](research/broad-source-sweep.md#animated-textures), [shape chunks](research/ea-shape.md) |
| Properties | [bpd](../src/bpd/), [flexprop](../src/flexprop/) | [BPD and endian conversion](BPD.md), [FlexProp and string CRC](FlexProp.md) |
| Math | [mathfun](../src/mathfun/), [matrix](../src/matrix/), [quaternion](../src/quaternion/) | [MathFun](MathFun.md), [matrices and vectors](Matrix.md), [quaternions and geometry](Geometry.md) |
| Collision | [geometry](../src/geometry/) | [Volumes](Collision.md), [partial matches](research/collision-batch.md), [distance and traversal](research/collision-distance-traversal.md) |
| Memory and containers | [memory](../src/memory/), [observers](../src/observers/), [stlport](../src/stlport/) | [Allocation](Memory.md), [observers](Observers.md), [containers](GameContainers.md), [algorithms](GameAlgorithms.md), [STLport](STLport.md) |
| Platform | [dolphin](../src/dolphin/) | [Dolphin SDK](Dolphin.md), [network libraries](Network.md) |
| Runtime | [lua](../src/lua/), [newlib](../src/newlib/), [libgcc](../src/libgcc/) | [Lua](Lua.md), [Newlib](Newlib.md), [GCC runtime](Libgcc.md) |

## Research and credits

[Future Mac port](research/mac-port.md) · [AI behavior tests](research/mac-port-ai.md) · [Player reports and mission tests](research/mac-port-player-reports.md)

Thanks to [kyleckroeger](https://github.com/kyleckroeger) for the
[PS2 investigations](research/README.md) on scripting, game data, music,
particles, and runtime behavior. The [EA GameCube comparison](research/ea-shared-code.md)
covers related games and shared code. Check findings from other versions against
the GameCube executable before using them as evidence for a match.
