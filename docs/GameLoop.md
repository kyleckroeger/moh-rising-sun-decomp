# Level loading and shutdown

The `mainloop_*` fragments in `src/game` reconstruct parts of the GR8E69
`mainloop.cpp` file record (symbol index 1467). Codex assisted this work from
the GameCube executable. Member names and enum values describe observed uses.
The fragments share the ProDG 3.8.1 profile. This identifies a working build
configuration only.

## Loading sequence

`Gameloop_LoadLevel` creates a draw context if needed, starts subtitles,
configures controllers and allocates 352 bytes for the world. It clears the
fixup index and worker state in `g_GameLoop` before entering the movie path.
The label and progress persist until updated. `Gameloop_Progress` skips a
zero fraction or a null label independently. The state queried by
`Gameloop_QueryState` is a different word, `g_LoopState`.

| Worker state | Foreground action |
| --- | --- |
| 0 or unknown | Select state 1 |
| 1 | Start asynchronous loading |
| 2 | Report file progress scaled by 0.6 and poll until the loader returns zero |
| 3 | Dispatch any foreground fixup and report progress from 0.6 to 0.8 |
| 4 | Update the world while streaming is positive and show compartment progress |
| 5 | Leave state unchanged and let the background job exit |

The 88-byte table at `0x802c5210` has eleven flag and function pointer pairs.
All flags are one, so the background worker runs the callbacks, yielding 20
ticks between checks. The order is 02, 03, 04, 05, 08, 09, 06, 07, 10,
Animation, 11. Animation was reconstructed separately in
[`AnimationBank.cpp`](../src/eala/AnimationBank.cpp). Phase 11 immediately
returns. The table is verified data and contributes zero code bytes.

The world update uses the virtual slot at +44, which resolves to
`CWorldObject::BeginUpdate` in the world table. The worker divides the float
at +0x138 by three times the word at +0x13c, using zero when the count is
zero. Phase 08 passes the return value of `CSkyBox::CreateInstance` directly
to `CScene::SetSkyBox`. Returning the stored singleton preserves the original
factory bytes. `WaitScreen` also uses a return value, multiplying the signed
tick count from `CScreenEAGL::Wait` by `CScreen::m_sTickValue`.

## Players and teardown

Phase 07 sets up seven 0x70-byte viewports in multiplayer. The first pair
splits the screen horizontally. The next four are quadrants and the last
uses the whole screen. The controller and player paths both index setup
records at `SCoreGameSettings + 0x32024 + 20 * i`. The port is a signed
byte at +15 and the view is the following byte. The co-op controller path
uses two profile indices. The multiplayer path uses player order directly.

The player allocation is 0x1f20 bytes here. The local view preserves the
offsets in [the player notes](PlayerObject.md), including the view word
at +0x10d8, player index at +0x10dc and embedded camera at +0x1150.
The store of a self pointer at +0x1c50 does not establish its role.
Camera setup uses the [half-angle convention](Camera.md) with
`DEFAULT_FOV` and `CCamera::ASPECT_4x3`. This agrees with kyleckroeger's
[Claude-assisted runtime research](research/ps2/runtime-rules.md#5-field-of-view).
The GR8E69 loads read 35.0 and 0.75 respectively.

The constructor installs the `BSGO_Player` table at +0x10e0. Shutdown calls
its `Destroy` slot before deleting the player through the scene node table.
Without a save point it clears each saved compartment ID and restores the
four entries of `g_idSet` to their indices. With a save point both operations
are skipped. Scoped allocation labels restore the previous DWI label on exit.

## Frame update, drawing and level transitions

`LoadLevelSettings` reads resource type 27. With no saved checkpoint, entry 101
supplies the initial compartment IDs. More than one ID causes four slots to be
cleared first. Entries 5 and 6 supply camera clip distances. The location and
time strings use table bases 226 and 238, with a zero-based mission and level
index and a fallback index of 11. The meaning of the eight bits taken from
entry 70 remains unknown.

The scene fog retains full RGBA bytes while the render context takes half of
each channel. The first default light receives a vector whose default
constructor sets only W. The callee reads XYZ, so the initial direction is
indeterminate. Slots 1 through 3 read XYZ from the level and normalize nonzero
vectors. The tests check those directions and leave the first unspecified.

`UpdateCameras` combines each player's camera transform with the scene-node
matrix. With two players, projection depends on co-op fullscreen, the setup
word at +0x32074 and the first viewport's dimensions. The frame update
preserves the pre-slow-motion delta for subtitles. A screenshot can zero the
delta before this copy. The multiplayer timer, sound servicing and subtitle
update lie on different sides of the pause and simulation checks.

`Gameloop_Draw` brackets world rendering with fog enable and disable calls.
Viewport assignment copies the rectangle, dimensions, view number, matrix
and two trailing words. The seven multiplayer slots have a 112-byte stride.
Two players select slots 0 and 1. The four smaller views start at slot 2,
and slot 6 supplies the full view. With three players the last HUD pass uses
the spare view to draw player zero's frag count. The final draw pass uses the
local identity matrix at `0x803e6b60` and its guard at `0x803e6ba0`. The
matrix, guard and other external storage stay in the original context.

`LevelPlayer.h` is a bounded view of the Phase07 allocation. Camera and HUD
offsets agree with the separate gameplay views. Padding after the HUD and
the words cleared during restart do not establish complete member types.
`Gameloop_Restart` reinitializes existing players and waits for both streaming
and one-shot audio. A multiplayer restart request skips the end screen in
`Gameloop_Level_Epilogue`. Its movie suffix shares the intro player's literal.

`tests/test_game_loop.py` compares original and rebuilt PowerPC routines
using synthetic resources and stubbed callees. The checks cover clip and
fog values, camera projections, frame timing, HUD and scene dispatch, score
timers, restart and outro paths. They do not exercise a running game or GPU.

## Movie comparisons

[`PlayDemoMovie_Update`](../src/game/mainloop_demo_update.cpp) now links all
272 bytes at `0x80168904` along with its 12-byte constant pool. The boolean
return inferred for the [shell playback overload](Frontend.md#shell-movies-localization-and-multiplayer-menus)
puts the caller's two argument loads in the original order. No changes to the demo's decision logic were needed.

Any input resets the timer. With no input, the shell checks the demo-screen flag
at 1,800 ticks. At 5,400 ticks the legal intro instead requests automatic playback
and sets the flag at `g_GameFlow + 0xc`. The field name `startingMP` remains tentative.

[`Gameloop_LoadLevelPlayIntroMovie`](../src/game/mainloop_intro_play.cpp)
matches all 596 code bytes and its eight-byte constant pool. In both legal
movie cases, setting playback during loading before clearing the skip flag
reproduces the original register allocation. The target retains the zero
save-point result across calls and reuses it to disable skipping. Borrowing
can change the requested heap size, so the return decision uses the original
request.

[`test_game_loop.py`](../tests/test_game_loop.py) runs the original and
rebuilt PowerPC routines in Unicorn with external calls stubbed. It checks
the callback order, state transitions, controller mapping, player and camera
setup, shutdown, input polling, idle demo thresholds and movie playback paths.
These isolated checks do not exercise thread scheduling, video decoding,
hardware or a running game.

## Boot and disc recovery

The GR8E69 file record for `Moh3.cpp` (index 384) ties the loader, core
initialization and recovery fragments together. The additional fragments
are AI-assisted reconstructions from the GameCube instructions and data.
The two `Game` virtual method names in `MohCore.h` describe startup and
shutdown call sites. The table offsets are known. The original slot
names and complete class declarations are unknown.

* `CheckForControllerReset` copies the 12-byte pad status for each port.
  A good sample with all bits in 0x1600 set starts a timer. It requests
  a reset only after more than 500 ms. A good sample without the chord
  clears that port's latch. An error leaves the latch alone.
* Both `LoadModule` overloads use the same image and section views.
  The path overload clears the section's memory size, reads the disk
  size rounded up to 32 bytes and flushes and invalidates the rounded
  memory range. A short section read retries. The outer loop calls
  `DVDClose` even on failed lookups or opens, and the close result
  controls its retry. The reset checks and module entry call remain in
  their original order. These are observations about this executable.
* `InitCORE` calls the argument-free `CScreen::Init` before setting the
  current screen. Missions 2 and 4 clear the co-op bit. In the shell
  (mission 1, level 16), startup preserves the player count and mode
  flags. Outside it, bits 30, 27 and 24 of the setup word select
  multiplayer, co-op and team deathmatch. The input, scene and
  asynchronous initialization calls retain their observed order.
* `RestartGame` uses the game-flow words at +4 and +12 directly as
  boolean arguments. The loader's 80-byte field at +4 takes a bounded
  79-character loading image name. The single pointer at
  `g_hMemoryCard` releases a reference, with virtual deletion on the
  final release. The temporary handle's scope ends before the disc
  transfer. Its name and the class-wide reference API remain inferred.
* `TEMP_DisplayMessage` uses a new viewport, draws four lines and
  stops feedback on all ports. Mode 1 applies the horizontal scale
  and a centered 660-unit projection. `DiscErrorCleared` waits twice
  and resumes sound. Both preserve the previous screen clear flag and
  end a frame only when they began it.

`tests/test_moh_boot.py` exercises original and rebuilt PowerPC bodies
with isolated state and stubbed callees. This checks call order and
branch effects without a real drive, reset, controller or display.

## Entry point and restart paths

The [entry point](../src/game/moh_main.cpp) matches all 2,264 code bytes
at `0x8005a5b8`. It handles startup, checkpoints, level restarts, disc
switching and the final handoff. The loader validity check
compares the stored word to one. The byte at profile +0x32020 supplies the
multiplayer time limit, scaled by 3596.4. The scan object is constructed and
destroyed around the cold-start branch even though no scan is issued here.
The card allocator at `0x801a5894` fills the caller's result slot and returns
its address. The scoped handle shares the ownership rules used by
`RestartGame`. Its allocation constructor models that observed ABI. The
128-byte read of `opening.bnr` precedes shutdown.

The shell mission and intro movie are set after the card popup class
initializes. The single-pass scopes are inferred. In particular, keeping
the demo reset, volume selection and update loop in the same scope
reproduces the allocation of r9 and r11 in the profile lookup. The native
unit emits 96 bytes of strings and constants at `0x80299388` and a separate
four-byte time scale at `0x802993e8`. This leaves the neighboring
[cheat reset constant](Startup.md) with its own owner.

The [PowerPC fixture](../tests/test_moh_boot.py) runs six cases up to the
first `CurrentLevelIsShell` call. It checks the cold-start mission and movie,
the alternate path through the loader word at +0x58, and valid game data
with both loading-screen branches. A validity word of 2 takes the same path
as zero. A separate check enters the block at +0x584, changes the settings
pointer during `ClearTimer` and compares both volume arguments for each
of the four profiles. The complete loop remains untested.

`mainloop_azimuth` shares the listener rotation with `GetAzimuthAndDistance`.
Both now match. The current measurements are in the progress snapshot.

## Game singleton and background worker

The eight functions beginning at `0x80172278` recover the Game and MohGame
lifecycles. `Game::GetSingleton` returns the address of `g_MohGame`.
The background thread occupies the member at +4. Initialization passes
3 and a stack size of `0x18000`, then assigns the name `Background`.
Deinitialization forwards to that thread. The shared view in
[Thread.h](../include/game/Thread.h) also serves the existing thread methods.
