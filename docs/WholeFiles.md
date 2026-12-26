# Whole source files

The matched code was reconstructed in small units, so one original file was often spread over several
sources with private views of the same types. This copy has merged them back. Only `Message.cpp`,
`particledef.cpp` and GCC's `libgcc2.c` are still in parts.

## Compiler setting

Merged units use ProDG 3.9.3 with `-fno-static-dtors`. The game registers no global destructors: it has
`_GLOBAL_.I` startup functions and no `_GLOBAL_.D`. With this option an ordinary global object produces the
original startup code, so a merged file doesn't need its separate `src/startup` unit. The compiler's help
text spells the option `-fno-static-dtor`; that spelling is accepted and does nothing. ProDG 3.8.1 rejects it.

This shows the setting reproduces the original bytes. It does not prove which compiler release was used.

## C++ in files named .c

Sources carry the name recorded in the symbol table. In `src/sound/ea` that is `.c` for 115 files that are C++: 64 of them
define functions with mangled names, so the original library was compiled as C++ in spite of the extension. Their manifests
pass `-xc++`, and a port's build has to mark them as C++ too. See [Sound.md](Sound.md#ea-audio-and-real-runtime-libraries).
`src/game/screenshot.c` and the Newlib math files (see [Newlib.md](Newlib.md)) also pass `-xc++`, but only because the
source needs it here: nothing shows which language the originals were.

## The EAGL libraries and -O3

The EAGL render library in `src/eagl` was built with `-O3`, that is `-O2` with `-finline-functions`. None of the files
merged so far matches without the flag, because it decides where the compiler writes the startup function: after the large
functions and before the small ones, which it keeps back as candidates for inlining. Without the flag the startup function
follows every ordinary function. The library was built without `-fno-static-dtors`:
the startup functions of `fonteagl.cpp` and `profiler_cmn.cpp` also destroy the files' global objects.

The EAGL animation library was probably built with `-O3`, which is `-O2` with `-finline-functions`: the compiler then
inlines small ordinary functions too, and writes them after the file's large ones, each group in source order. Four files
show it. In `BoneMask.cpp`, `operator~` has two ordinary constructors inlined. In `FnTurnBlender.cpp` the methods can
stand in an ordinary order only with the flag; one of them was inlined in its only caller, and the linker dropped its copy.
`MemoryPoolManager.cpp` stores the string of its small `InitAux` before the constant of its large `NewFnAnimAux`, but has
their code the other way round. `DeltaChan.cpp` comes out in the order of its classes, with every constant and class table
in place, even that of a dropped `FindLowerKey`.
Constants that no function owns can come from such a copy, so try this before adding a stand-in.

| Exact | Files |
| --- | --- |
| only with the flag | `device.cpp`, `device_cmn.cpp`, `rendermethod.cpp`, `rendercontext.cpp`, `rendercontext_cmn.cpp`, `viewport.cpp`, `viewport_cmn.cpp`, `model.cpp`, `fonteagl.cpp`, `singledraw.cpp`, `profiler_cmn.cpp`, `state.cpp`, `tar.cpp`, `tevstage.cpp`, `transform.cpp`, `BoneMask.cpp`, `MemoryPoolManager.cpp`, `DeltaChan.cpp`, `FnTurnBlender.cpp` in its present order |
| only without it | `FnRunBlender.cpp`: with the flag the ordinary methods give the same code, but its smallest stand-ins move to the end; `CompoundChannel.cpp`: the code is the same, but `Eval` comes before the small methods |
| either way | `cmnstateprop.cpp`, `sympool.cpp`, `dlopen.cpp`, `RawStateChan.cpp`, `RawPoseChannel.cpp`, `FnPoseBlender.cpp`, `FnStatelessQ.cpp`, `FnStatelessF3.cpp`, `ScratchBuffer.cpp`, `FnDeltaQ.cpp`, `FnDeltaQFast.cpp`, `PhaseChan.cpp`, `FnPoseAnim.cpp`, `FnRawPoseChannel.cpp`, `FnAnimMemoryMap.cpp` |

## Shared strings

The compiler stores the strings of an ordinary inline function when it reads the function's header, even if
the function is never called. The string pool at the start of a file therefore records which headers it
included, and in what order. `include/game/GameObjects.h` reproduces the pool most gameplay files share.

An empty string leaves one zero word, which is easy to take for padding. The movie player's files that read
`RcmpSubtitle.h` all have one, from `AV_SUBTITLE`'s allocation operator.

## Inlines of a class whose table a file owns

A file that defines a class's first out-of-line virtual emits the class's table and also every inline of the class, at the
end of its code and constants. The original linker dropped the unused copies, but their constants stayed: the inline
`CImpact` constructor's are near the end of `impact.cpp`'s pool. The dropped copies are listed in a manifest's
`discarded_functions`.

A small inline that its only caller *calls* instead of expanding was probably reached through another inline that stands
before it in the class. The compiler finishes in-class bodies in order, so the first one is done before the second can be
expanded in it; the caller then expands the first and keeps the call. `cSoundMan::Shutdown` before `RemoveSoundBanks`
and the helpers before `CCRC::Reset` are examples. Likewise, an inline virtual only comes out if every ordinary virtual
before it is pure or also inline, as in `ChoreographerClient`.

A template instance that a file owns but never calls can come from an in-class body it doesn't use: `Moh3.cpp` has the
`_M_erase` of `CFengInterface`'s set only because the header defines that class's destructor.

Inlines of base classes and helpers come out the same way, as weak copies (see the last section), in the order their
headers were read. Common ones, with the constants they leave:

| Weak copy | Constants |
| --- | --- |
| `CMatrix::GetSlot`, in files that call it and read `ISceneNode.h` | `1, 0` |
| `ISceneNode`'s vector getters, with its table | `0, 1, 0, 1, 0, 0, 1, 0, 1` |
| `IVolume::GetRadius`, with its table | `-1` |
| `CLine3::Set`, in files that call it | `1` |

## Stand-ins

The original linker removed functions that nothing called, but their constants and strings stayed. A stand-in
supplies them, only where the pool holds a value that no surviving function uses. Names and bodies are guesses.

| Stand-in | What the original still holds |
| --- | --- |
| `MorphOperationName` in `MorphNames.h` | Its three strings, in every file that includes the character headers. |
| `CCRC::NewUnknown250`, `NewUnknown259` and `NewUnknown268` in `CRC.h` | Three allocation labels after `New32`'s, in every file that includes the header. |
| `DoMMGPointCheck` in `bsbifunc.cpp` | Its message, `"DoMMGPointCheck is deprecated!\n"`. Frontline has the function. |
| `AnimShape::StepToPreviousFrame` in `anim_texture.cpp` | A `-1.0f` right after `StepToNextFrame`'s `1.0f`. |
| `TurnOperand::UnknownBeforeGetTaskDuration` in `Operations.cpp` | A `0.0f` between the string of `ScriptOperator::Eval` and the constant of `GetTaskDuration`. |
| `State::UnknownBeforeLoad` in `State.cpp` | An allocation label, `"source/Character/State.cpp:182"`, between the strings of `Init` and `Load`. |
| `State::UnknownBeforeGetSubstateIndex` in `State.cpp` | The string `")"` between the strings of `Load` and `GetSubstateIndex`. |
| `CAIPhysics::GetPosition` in `AIPhysics.cpp` | A `1.0f` between the constants of `UpdatePositionFrom` and `CalculateDirectionsFromCoord`. |
| `CAnimObject::GetVelocity` in `AnimObject.h` | A `1.0f`, as a copied vector leaves, right after `GetWorldLinearVelocity`'s in `anim_obj.cpp`. |
| `FindSkinMaterialVariables` in `SkinMaterialVariables.h` | `"EAGLAnimationBuffer"`, `"EAGL::ViewPort::gpViewMatrix"` and `"g_pMOHLightBlock"` in `anim_obj.cpp`, between the shared headers' strings and its own. |
| `CStaticObject::GetVelocity` in `StaticObject.h` | The same in `static_obj.cpp`. |
| `CStaticObject::SetPathFlag` in `StaticObject.h` | An int conversion and `0.01f` after that. `BIFunc_MechSetPathFlag` in `bsbifunc.cpp` still matches when it calls this inline, so only its name is a guess. |
| `RemovedFunction` in `Soldier_object.cpp` | A `1.0f` and a `0.0f` between the constants of `CommitUpdate` and `BumpType`. |
| `CSoldierObject::RemovedFunction1` to `7` in `SoldierInlines.h` | `1, 1, 1, 1, 1, 0, -1, 0, -1, 1, 1` between the constants of `SetUpperTranslation` and `SetMood` at the end of `Soldier_object.cpp`'s pool. The split follows from the repeated constants. |
| `CSoldierObject::RemovedFunction8` in `SoldierInlines.h` | The `1.0f` that ends the same pool, after the constants of `SetBlink`. |
| `CSoldierObject::SetMood` in `SoldierInlines.h` | Not a stand-in: `Init` and `BIFunc_SetMood` hold its code, and its `1, 0.7, 0.8` stay in the same pool. Frontline has the function. |
| `CAILocomotion::GetArbitraryPoint` in `AILocomotion.cpp` | A `1.0f` between the constants of `UpdateArbitraryPoint` and `GetCurrentObjectivePosition`. |
| `CCoverPoint::CCoverPoint()` in `CoverPoint.cpp` | The startup function's name, which is taken from the file's first function. |
| `CCoverPoint::CheckLineCollision` in `CoverPoint.cpp` | `1.0f, 1.5f, 0.8f` in the middle of the pool. Frontline has the function, with these distances. |
| `CAreaPathNode::ContainsPoint(const CVector2 &)` in `AreaPathNode.cpp` | A `0.0f` and a `1.0f` between the constants of the functions around it. |
| `CAreaPathNode::GetClosestLink` in `AreaPathNode.cpp` | `1000000000.0f, 1.0f` between the constants of the functions around it. |
| `CAIObject::GetUnknownVector` in `CAIObjectSetup.h` | The `1.0f` that ends `AIObject.cpp`'s pool, after the constants of the four inline members before it. Those four are inlined into other files, so their bodies are known. |
| `CAITargeting::ChooseGrenadeShot` and `RemovedFunction` in `AITargeting.cpp` | The grenade throws' `0.349, -1, 0.785, 0.087`, then a `-0.5f`, between the constants of the functions around them. |
| `GetObjectiveName`, `GetCombatModeName`, `GetPeekModeName`, `GetTeamName` and `RemovedDebugText` in `BotState.cpp` | The names from `Health` to `German` and the bots' debug text after `s_pszStateName`'s strings, in this order, then `1, 0`; and eight unused words of data. The orders of the names are those of the members' values. |
| `RemovedTurnLimit` in `Bot_Object.cpp` | `-pi, pi, 2 pi, pi / 30` between the constants of `UpdateAI` and `ShootEnemy`; the first three wrap an angle in `CalcMove` too. |
| `RemovedFunction` in `BotState.cpp` | An `8.0f` between the constants of `SetNewObjectivePos` and `GoalReached`. |
| `RemovedFunction1` to `9` in `BotArea.cpp` | Thirty constants in five places of the pool, among them `0.5, 0.707, -0.707` beside `StealthLook2`'s, and six unused words of data. The split into functions follows from the repeated constants. |
| `RemovedShrinkAreaMesh` in `BotArea.cpp` | The four messages of `ShrinkAreaMesh`, of which the surviving function keeps only the stack frame. |
| `RemovedFunction1` to `3` in `AIFilter.cpp` | `1, 1`, the grenade throws' `0.349, -1, 0.785, 0.087`, and `1` at the end of the pool, besides `CLine3::Set`'s weak copy. |
| `CScriptedGag::UnregisterAction` in `ScriptedGag.cpp` | Its message, the last string of the file. |
| `RemovedFunction`s in `AIPlayerDoodad.cpp` (2), `AISoldierDoodad.cpp`, `AITankDoodad.cpp`, `AISoldierObject.cpp` (2), `AIPhysics.cpp` (2), `AISnap.cpp` and `AIActivityZone.cpp` | `100.0f` twice in the first, and `1.0f` for each of the others, at the end of the pools. |
| `RemovedFunction` in `AISplinePath.cpp` | A `1.0f` and a `0.0f` between the constants of `CAISplinePathBreakdownPoint`'s constructor and `WasCrossedDistance`. |
| `GetHighLevelStateName` in `AIObject.cpp` | The strings `other`, `idle`, `curious`, `alert` and `attack`, between the constants of the functions around it. |
| `RemovedFunction` in `AIObject.cpp` | A `1.0f` and a `0.0f` between the constants of `PerformCollisionTest` and `ComputeStatusDistance`. |
| `CanFire`, `SetFireDirection`, `SetFirePosition` and `ClearFireTimer` in `Weapon.h` | `0, 1, 1` before the constant of `CWeapon::GetPosition` and `0` after it. Callers repeat their code. |
| `SetModelOffset`, `SetModelRotation` and `SetModelScale` in `PlayerWeaponObject.h` | Three `1.0f`s that end `player_weapon_object.cpp`'s pool, behind `CMatrix::GetSlot`'s. The order of the three is a guess. |
| `RemovedFunction1` to `4` in `player.cpp` | `140` before `DEFAULT_FOV`, and `1, 5`, `1, 0.5, 2.5, 0, 100, 50` and `1` between the constants of `EjectMountedMGShell` and `AimAdjust::UpdatePlayer`. The split follows from the repeated constants. |
| `RemovedInline1` to `4` in `PlayerObject.h` | `1, 1, 1, 0, 0, 1`, which end `player.cpp`'s pool behind `CPlayerObject::GetWorldLinearVelocity`'s constant. |
| `SetMovieExtension` in `PauseMenu.cpp` | The string `.MAD` after the constants of `CheckCheatCodes`. The two movie functions that follow no longer play anything; other files replace a movie's extension with it. |
| `PromptUserMessage(unsigned int, PopUpMessageHandler *)` and `RemovedFunction` in `pumhandler.cpp` | The constants 3.5, 1, 5, 320, 1.0 and 20 between the other `PromptUserMessage` and `StartupSubtitles`. Frontline has the first function there, with a fixed time and place; these are Rising Sun's times and places. The function that used the 20.0f is unknown. |
| `RemovedFunction` in `bsutil.cpp` | A `1.0f` between the constants of `BSUtilUpdate` and the next allocation label. |
| `RemovedFunction` in `motionblur.cpp` | A `0.0f` between the constants of `Update` and `Pause`. |
| `CFont::CFont()` in `font.cpp` | The startup function's name, which is taken from the file's first function. |
| `Serialize_MemManager::alloc` in `serialize.cpp` | The startup function's name, which is taken from the file's first function. |
| `RemovedAngleFunction`, `RemovedToleranceFunction` and `RemovedRandomTest` in `MathFun.cpp` | `0, 2 pi` before the constants of `MathFunNormalizeAngleNegativePiToPi`, `0.01, -0.01` after them, and three messages with `0, 0.1, 100` before those of `MathFunRandomReal`. |
| `RemovedFunction` in `quaternion.cpp` | `1, 0.001` between the constants of `Normalize` and `GetMatrix`. |
| `g_particleTimers` in `particlesystemmanager.cpp` | The startup function's name, which is taken from the file's first initialized global. |
| `CLight::RemovedFunction1` and `RemovedFunction2` in `light.cpp` | `0.0, 1.0, 1.0` between the constants of `CLight`'s constructor and `IsVisible`. |
| `EAGL::UnknownBeforeInitialize` in `dlopen.cpp` | The string `"Model"` between the strings of `Resolve` and `Initialize`; `ModelType` has its own copy. |
| `EAGL::DynamicLoader::AddPatchAddress` in `dlopen.cpp` | Its label, `"DynamicLoader::AddPatchAddress"`, after `dlsym`'s constants. |
| `Unknown1` to `Unknown5` in `dlopen.cpp` | The bytes `""`, `"R"`, `"h"`, `""` and `"Id"` between and behind the type names. |
| `ScratchBuffer::AllocateBuffer` in `ScratchBuffer.cpp` (EAGLAnim) | The allocation label `ScratchBuffer::mBuffer`. The other two functions are in the original. |
| `FnRunBlender::BlendBeginFacing`, `BlendEndFacing` | A `0.0f` and the integer conversion's double after `BlendFacing`'s constants. `FnTurnBlender` has functions of these names. |
| `FnRunBlender::ComputeAlignQ`, `UnknownRange`, `UnknownZero` | `1.0, 0.5, 0.0`; `9999999.0, -9999999.0`; and a `0.0f` before `EvalVel2D`'s constants. |
| `PhaseChan::FindMatchTime` in `PhaseChan.cpp` | `0.0`, the integer conversion, `255, 360, 180` and `0.5` before `Eval`'s constants. The reference has the function; the body follows `FnRunBlender::FindMatchTime`. |
| `FnPoseBlender::UnknownBlend1` to `UnknownBlend6` | Six pairs of `0.0, 1.0`, the constants of `FastQuatBlendF4`: two before `Blend`'s and four before `EvalSQT`'s. |
| `EaglParticleSystem::AllocModel` in `eaglparticlesystem.cpp` | The name of the startup function, which is that of the first function of the file. |
| `CParticleSystem::RemovedFunction` in `particlesystem.cpp` | A `1.0f` and a `0.0f` between the constants of `GetParticleAcceleration` and `SetSystemInitialVelocity`. |
| `CParticleSystem::SetSystemAcceleration` in `particlesystem.cpp` | A second copy of `SetSystemInitialVelocity`'s two constants. Frontline has the function. |
| `freopen` in `MallocInit.cpp` | The same: the startup function is `_GLOBAL_.I.freopen`. Nothing else in the game defines it. |
| `RCMP::RemovedFunction` in `avplayer.cpp` | One more unsigned conversion constant between those of `GetFrame` and `IsTimeForDecode`. |
| `RemovedFunction` in `subtitlevd.cpp` | `0, 0.8`, a signed conversion constant and `640, 480, 20, 0.75` between the constants of `CreateWrappedStrings` and `Draw`. |
| `RemovedFunction` in `font.cpp` | The unsigned conversion constant and a `0.5f` between `DrawText`'s and `GetRenderedSize`'s constants. Frontline has `DrawTextCentered` there. |
| `RemovedFunction1` and `RemovedFunction2` in `LoadImage.cpp` | `0.5, -0.5, 0, 1, -0.5, 0, 1, 0.5` before `LoadGameConfigFile`'s string. |
| `RemovedShapeTypeName` in `sprite.cpp` | Eleven names from `"SHP_TYPE_4BPP"` to `"SHP_TYPE_UNKNOWN"` before the constructor's message. |
| `RemovedFunction1` and `RemovedFunction2` in `sprite.cpp` | A `1.0f` and the label `"source/gfx/sprite.cpp:375"` between the constructor's message and `Init`'s `1.0f`. |
| `RemovedFunction` in `Screen.cpp` | Seven words of `.data` among the file's own variables that no surviving function uses: five zeros, `0x40000` and `0xc000`. |
| `TLT_LoadFileFromDebugBigFile` and `TLT_LoadFileFromPauseBigFile` in `toilet.cpp` | Their messages, `"!!!! File %s not found in debug bigfile\n"` and the same for `pause`, before `TLT_LoadFileFromLevelBigFile`'s. |
| `RemovedFunction` in `rtc.cpp` | Five allocation labels, `"source/rtc.cpp:93"` to `"source/rtc.cpp:327"`: nothing of the archive's builder is left but these. |
| `RemovedFunction` in `mainloop.cpp` | The constant of an integer-to-float conversion at `0x802abc50`, between those of `Gameloop_Progress` and `LoadLevelSettings`. Neither of them, nor `GetFrameCount` between them, converts an integer. |
| `CVolSphere`'s copy constructor, `operator=` and `SetCenter` in `Sphere.h` | Three `1.0f`s among the literals of the class's own inline members, at the end of `sphere.cpp`'s pool. Frontline has the last two. |
| `CVolFrustum::UnknownVector` in `VolFrustum.h` | The same, one `1.0f` at the end of `frustum.cpp`'s pool. |
| `RemovedFunction1` and `RemovedFunction2` in `world_volume.cpp` | Two `1.0f`s between the constructor's constant and `UpdateExtents`'. |
| `RemovedFunction1` and `RemovedFunction2` in `animated_volume.cpp` | Two `1.0f`s between the constructor's constant and `TransformSubVols`' label. |
| `RemovedFunction` in `fiber.cpp` | A `1.0f` between the constants of the line constructor and `Create`. |
| `RemovedFunction1` and `RemovedFunction2` in `capsule.cpp` | Two `1.0f`s before `Create`'s, the first constant of the surviving functions. |
| `CCamera::UnknownVector1` and `UnknownVector2` in `Camera.h` | Two `1.0f`s after the inline default constructor's constants, at the end of `camera.cpp`'s pool. |
| `RemovedFunction1` and `RemovedFunction2` in `box.cpp` | Two `1.0f`s between the constants of `SetCorners` and the box-box test. |
| `CVolBox::GetCenter`, `GetAxis`, `UnknownVector1` and `UnknownVector2` in `Box.h` | Four `1.0f`s after the inline setters' three `0.5f`s, at the end of `box.cpp`'s pool. Frontline has the first two. |
| `RemovedFunction1` to `4` in `scene.cpp` | A `1/64` before the constants of `AddPlayer`, and `1, 1, 1` between those of `VisitAllNodesInVolume` and `Update`. |
| `CCollision::Reset` in `collision.cpp` | A `1.0f` between the constants of `Test` and `AddConstraints`. Frontline has the function there, unused as well. |
| `RemovedFunction1` to `3` in `collision.cpp` | `0, 0.01, 1`, `0.01, 1, 0.000001` and `1, 0, 0.00349, 1.00002` after `SatisfyConstraints`' constants. |
| `RemovedFunction` in `cdbgeom.cpp` | `1e-5, 1, 0` before the triangle's line test, which has the same three. |
| `CCDBObject`'s copy constructor in `cdbobject.cpp` | A `1.0f` between the constructor's constant and `Init`'s. Frontline has it there. |
| `RemovedFunction1` to `6` in `cdbobject.cpp` | `1, 0` before `TestCollisionWithTriGroup`'s, `1` before the sphere test's, and `1`, `1, 0`, `1`, `1, 0` after the line test's. |
| `GlobalColorModifier::SetOffset(const CColor &)` in `draw_context.cpp` | `SetScale(const CColor &)`'s conversion constant and `1/255` once more, right after them. |
| `RemovedFunction1` and `RemovedFunction2` in `draw_context.cpp` | `0, 1` between the constructor's constant and `GetFogValue`'s, then `1, 0, 0.5` and the signed conversion constant before `BeginDraw`'s. |
| `cSoundMan::UnknownBeforePauseBankSounds` in `SoundMan.cpp` | A `0.0f` and a `1.0f` between the string of `GetFreeStream` and the constant of `PauseBankSounds`. |
| `ResetOneShotBank` in `sound.cpp` | Its message, `"Waiting for one shot sound bank to finish loading...\n"`. Frontline has the function. |
| `AmbientTrack_Stop` in `sound.cpp` | Its message, which names it. |
| `AiVocalsSoundEvent::AiVocalsSoundEvent()` in `Moh3SoundEvents.h` | An eleventh `0.0f, 1.0f` pair at the end of `Moh3SoundEvent.cpp`'s pool. The classes' other default constructors and the startup function account for ten. |
| `CCompartment::RemovedFunction` in `compartment.cpp` | A `1.0f` between the constants of `InitGeomExt` and `CullTreeNodes`. |
| `FindCompartmentMaterialVariables` in `CompartmentMaterialVariables.h` | `EAGL::ViewPort::gpViewMatrix` and `Compartment::Lights` between the shared headers' strings and `compartment.cpp`'s own. |
| `DeviceExtension::NewTextureRenderContext` and `DeleteTextureRenderContext` in `device.cpp` | Their deprecation messages, which name them. |
| `RenderContextExtension::SetPS2StyleOverBright`, `GetPS2StyleOverBright`, `StartDataStuffing`, `SetFogParameters` and `GetFogParameters`, and `RenderContextExtensionBase::GetMaxAnisotropy` in `rendercontext.cpp` | Their deprecation messages, which name them. |
| `SetMipmapLODBiasOverride`, `UnknownFrameCycles`, `UnknownIndirectMatrix` and `UnknownProfile` in `rendercontext.cpp` | `3.99, -4.0`; an unsigned conversion constant; the nine floats of an indirect texture matrix; and the strings `End Frame` and `Wait for GP`. |
| A disabled message in `RenderContext::EndFrame` in `rendercontext.cpp` | `"ASSERT - external frame buffer address is out of bounds\n"`, among the strings of that function. |
| `EAGLFont::UnknownProfile` in `fonteagl.cpp` | The strings `Start Font Draw`, `Draw Char`, `Draw Char Array` and `End Font Draw`, after the constants of `startdraw`. |
| `ProfilerRegion::UnknownZero1`, `UnknownUnsigned` and `UnknownZero2` in `profiler_cmn.cpp` | A `0.0f`, an unsigned conversion constant and a `0.0f` at the end of the file's pool. |
| `RenderMethod::InsertUserDraw`, `SetVolatileBufferSize`, `GetVolatileBufferHighWaterMark`, `ResetVolatileBufferHighWaterMark`, `GetCurrentVolatileBuffer`, `StartDataStuffing`, `StuffData` and `StopDataStuffing` in `rendermethod.cpp` | Their deprecation messages, which name them. |
| `RenderMethod::UnknownProfile` in `rendermethod.cpp` | Eight names from `Poly Submission` to `Deferred Draws` after those messages. |
| `GeoPrimStateExtension::UnknownProfile` in `state.cpp` | The string `Set State`, the last of the file. |
| `RemovedFunction1` and `2` in `line.cpp` | A `1.0f` before the constants of `CLine3::GetProjection`, and `1, 0.0001, 0` after them. |
| `RemovedFunction1` and `2` in `trig.cpp` | The constants of an angle's conversion, twice before `MathSinCos`'s own. |
| `AngleTolerance` in `plane.cpp` | Its `0.00174532796f` at the end of the pool. Frontline has the function in the same place. |
| `RemovedBitFieldAllocation` in `bitfield.cpp` | The file's only string, `"EAGLInternal::BitField"`, of the form that labels allocations. |
| `RemovedFunction1` to `18` and `Transform::BuildTranslate` in `transform.cpp` | Runs of `0`, `1`, `-1`, `360`, `±0.00001` and `0.017453292` (degrees to radians) before and after the constants of `BuildScale`, `BuildIdentity` and `AppendTranslate`. A new function starts where a value repeats, so this is the smallest number. `AppendTranslate` has the body of `BuildTranslate`. |
| `ViewPort::UnknownSign` and `UnknownScale` in `viewport.cpp` | `0, -1, 1` and a second `1.0f` between the constants of the functions around them. |
| `DynamicModel::UnknownIdentity`, `UnknownDisplayList`, `UnknownDrawName`, `UnknownUnsigned` and `UnknownSigned` in `model.cpp` | `1, 0`, the strings `DisplayList` and `Dynamic Model Draw`, and the two conversion constants. |
| A disabled allocation in `DynamicModel::AddGeoPrim` in `model.cpp` | Its label, `"Dynamic Model DrawArray list"`, among the strings of that function. |
| `RemovedSetPivot` and `RemovedSetSize` in `FEObject.cpp` | `0, 0.000001` before and after `SetPosition`'s own. That the neighbours set the pivot and the size is a guess. |
| `RemovedScrollName`, `RemovedCopyConstructor`, `RemovedCopyProperties` and `RemovedFunction1` to `3` in `FEListBox.cpp` | The strings `Scroll Left` to `Scroll Down` before the constructor's constants; the label `:118` with the constructor's `0, 1, -1/720` again; the labels `:180`, `:192`, `:204` and a new cell's `1`; and three `0.0f`s before `ScrollSelection`'s. `FECodeListBox` has a copy constructor and `CopyProperties` in that place. |
| `RemovedFunction` in `FECodeListBox.cpp` | A `0.0f` and both integer conversion constants between the constants of `AllocateStrings` and `Update`. |
| `RemovedFunction1` and `2` in `FEEvent.cpp` | The allocation labels `:36` and `:122` before `SetCount`'s `:161`. |
| `RemovedFunction` in `FEMath.cpp` | `0.00001, 0, 1` before the constants of `GetMatrix`. |
| `RemovedAllocateRequests` and `RemovedAllocate` in `FEPackage.cpp` | The file's bare name and the labels `:1030`, `:1032` and `:1045` between `UpdateObjectTracks`'s labels and `SetNumLibraryRefs`'s `:1079`, and `:1154` at the end. |
| `RemovedOutputWarning` in `FengInterface.cpp` | `"OutputWarning '%s'\n"` before the string of `RegisterUIObject`. The class table has the base's inline `OutputWarning`, so it was no override. |
| `RemovedMapControllers` and `RemovedFunction` in `shellManager.cpp` | `"Checking for attached controllers...\n"` and `"Mapping controllers for %d players\n"` before the strings of `LocalizeObjects`, and the `20.0f` that ends the pool. |
| `RemovedFunction1` and `2` in `StaticScreen.cpp` | `FLT_MAX, 0`, then `0, 128, FLT_MAX, 1` and both integer conversion constants, between the constants of `DrawLoadingScreen` and `DrawLoadingProgress`. |
| `RemovedLookup` and `RemovedHandleLevelStartEvent` in `packageHandler.cpp` | `"Hash lookup failed."` before the messages of the hash overloads of `EnableButton`, and `"Select Level 01"` to `"Select Level 11"` before `HandleCoopLevelStartEvent`'s eleven names. |
| `RemovedFunction` in `GameSettings.cpp` | The string `Typewriter` and a `0.0f` between the strings of `CalculateCumulativeStats` and `StoreSaveData`. |

## Storage the manifests can declare

- **Static members without an initializer.** SN emits them as commons, and the original linker placed them apart
  from the file's other storage. A unit that defines one lists it under `commons` with its address and size.
  Each must be one complete global object of the original, and only one unit can own it.
- **Secondary vtables.** A class with several bases has further tables, named `_vt.CLASS.BASE`. They map like
  primary vtables and get the same check for one complete object.
- **Weak functions.** SN puts an inline function that is emitted out of line in a section of its own, and the
  original linker gathered these away from the file's code. A section named `.gnu.linkonce.t.SYMBOL`, with
  `target_name` `.text`, owns that one complete function.
- **Template instances.** Without `-fno-implicit-templates` a whole-file unit emits the STLport
  templates it uses, as weak functions. The first file in link order that emits one owns it, and its bytes count as
  that game file's and no longer as library code.
- **Weak copies.** Many files emit the same inline function or class table. The original linker kept one copy
  and dropped the rest, but each file's own float constants stayed in its pool. `weak_copies` names the ones a
  unit emits and doesn't own. Each must equal the kept copy word for word, or use an equal number or string from the
  unit's pool. They count toward nothing. Look for one of these before adding a stand-in.
- **Unnamed namespaces.** SN names them after the source path and six characters: the compiler's process
  number in base 62, lowest digit first (`QFaaaa` is 1964). `source_path` is the original path, which the
  unit is compiled from, and `compiler_process` the original's number. The build writes that number into the
  names, and nothing else, in place of its own. Write a real `namespace { }`, not `__asm__` names.
- **Dropped exit functions.** Compilers before `-fno-static-dtors` also write `_GLOBAL_.D.NAME`, which destroys
  a file's global objects, and list it in `.dtors`. The original's list is empty, so its linker removed both.
  `dropped_destructor` names the function, which must also be in `discarded_functions`; the build then checks
  the list entry and links the object without it.
- **Pictures inside a file's data.** `MemoryCardGC.cpp` holds the save icon and banner as arrays. They are the game's
  artwork, so the repository leaves them out: the arrays and the three small variables behind them are `extern`
  declarations for the original data. A port has to load the pictures from the user's own copy and define all five.
- **Stripped weak functions.** The original linker dropped weak functions that nothing refers to. One that a
  unit emits and the original lacks goes in `discarded_functions`; nothing that stays may refer to it.
- **Data behind a gap.** Where bytes the source does not define (such as artwork) stand between a file's variables,
  put the later ones in a section named `.data.NAME`, with `target_name` `.data`. `.rodata.NAME` works the same way.
