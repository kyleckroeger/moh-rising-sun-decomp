# Front-end and game settings

Rising Sun code with no Frontline counterpart. The evidence is the GR8E69 disassembly,
its symbol table and the existing headers. Exact native output is strong evidence for this target;
it does not establish every original type or statement.

## CGameSettings and its saved data

Verified by matching code: `CGameSettings` points at a `SCoreGameSettings` block of 0x321ec
bytes. The constructor compares that with `GameSettingReserve`, an absolute symbol of 0x321f8
in the linked image, and `Init` prints both. The block holds a language word,
four `SPlayerProfile` records of 0xc598 bytes at `+4`, the current `SSaveData` at
`+0x31664`, a separate `SPlayerStats` at `+0x31fb8`, the multiplayer player entries,
death-match statistics and a table mapping players to profile indices at `+0x321e0`.
An `SSaveData` is 0x954 bytes and each profile holds twenty at `+0x6c`. Struct tags come
from method symbols; `SPlayerStats`' four counters are named by the `Set_` methods.

Inferred: other member names describe what the code does with them. `SSaveData`'s
closing fields are called a time stamp only because their widths (16, 4, 6, 5, 6 and 6
bits) fit one. `inCoop` and `inMultiplayer` are two `g_Shell` flags: `UpdateUnplugged` chooses the controller
checks by them, and `CGameSettings` tests them alongside `g_bCoopMultiplayer` and
`g_bInMultiplayerMode`. The array bound of 20 saves is from the
space between `+0x6c` and the next known field.

Runtime remains untested.

Each accepted fragment shares `GameSettingsViews.h`, whose views of the player, shell and
pause objects hold only the members these methods touch.

`SPlayerProfile` keeps one `SPlayerStats` per level at `+0xbafc` and a co-op set at `+0xbf68`,
eleven each, indexed by level minus one; `CalculateCumulativeStats` adds the level's deltas to them,
and it names the two counters at `+4` and `+6` of `SPlayerStats` as completed main and bonus
objectives. `Add_MPPlayerKilled` names the death-match counters and the team scores at `+0x32138`, and
ends the match when a byte at `+0x32021` is reached. `SLevelStatsSummary` is a descriptive name for
the 52-byte value `GetLevelStats` and `GetTotalStatsForLevel` return; the original's name is not in
the symbols. `PerformanceStars` is an original tag, and its values are observed as star counts from
zero to three. `CalculatePerformanceRating` reads its thresholds from level resource 27, records 71
to 79, and defaults its top bonus threshold to the level's bonus objective count.
`Timestamp` is the save time's class, per `Now__9Timestamp`.

The [settings notes](research/frontend-profile-reset.md) cover the SKU parser
and its shared `game` literal, save-point dispatch, difficulty, slow motion,
multiplayer resets and the guarded player profile reset. The player reset
now reproduces the shared `DEFAULT` literal owned by the movie settings
fragment. Its remaining differences are in the generated instructions.

## FEng library

The [animation and list-box follow-up](research/feng-animation-lists.md) documents
the exact and measured partial bodies built on these interfaces, including
original wrap, resize, callback and floating-point edge cases. The
[package, object and localization batch](research/feng-packages.md) extends those
interfaces to package parsing, object copying, script events and rendering. The
[input, lifecycle and reader follow-up](research/feng-lifecycle.md) adds controller
and mouse processing, engine/object updates, package commands and the remaining
large locale/script readers, with exact and partial accounting kept separate.

Rising Sun's front end runs on EA's FEng library. Source paths in allocation labels name its
files (`source/FEngine/FEWideString.cpp`), and symbols give the classes and methods. Verified by
matching code: `FEMinNode` holds two links and its table at `+8`; unlinking writes `0xabadcafe`
into both links. `FEMinList`, `FERefList`, `FEPackageList`, `FEMsgTargetList`, `FEJoyPad`,
`FEMouse`, `FEColor` and `FEWideString` are as in `FEngLists.h` and `FEngStrings.h` or their
source files. Inferred: member names, and that the fields shown are all a class holds.
`FEMinNode`'s destructor has a weak out-of-line copy in the image, so the real class defines it
inline; these units only call it through the table, so the declaration is enough for them.

`FEngine` keeps three lists at `+0xf0`, `+0x100` and `+0x110`, a stack of sixteen package-name
markers and a ring of thirty-two remembered package buttons. `PackageHandler` holds its table at
`+0x4c`. All three `SetObjectString` overloads are in
[packageHandler.cpp](../src/frontend/packageHandler.cpp), with the `EnableButton` methods that share
their string. The third takes a pointer to a type mangled `Uw`. Its original spelling is unknown; the
source declares it as `const unsigned short *`.

`CShellMovieSettings` holds the `game.cfg` movie paths, named by their keys: four types of eleven
entries of three 64-byte strings, a demo entry and a credits entry, starting at `+0x84`. It ends at
`+0x2304`, which fixes the position of `ShellManager`'s following members.

`FEMessageResponse` objects come from a static pool. `FEPoolNode`'s name and arguments are in its
table symbols, and `source/FEngine/ObjectPool.h:87` labels its allocation; the methods and members in
`FEObjectPool.h` are descriptive. `FEMinNode` and `FEMinList` construct inline. The destructors, `Clone`
bodies and pool templates are ordinary inline members of the FE headers: every file that uses one emits a weak
copy, and the original kept the copy of the first file in link order, which owns it here (see
[whole files](WholeFiles.md)). Static pool objects (`NodePool`) are declared but not defined yet: the original
static initializers have no destructor arm, and defining the object here gives one.

`FESlotPool.h` holds the block allocator: an `FEMultiPool` is a list of `FESlotPool`s by block size, and
each pool a list of `FESlotNode`s of 32 blocks tracked in a 4-byte mask. `FEScript.h` holds
`FEScript` (pooled like `FEMessageResponse`), `FEKeyTrack` and `FEKeyNode`, whose sizes come from their
pools and allocations. `FEKeyTrack`'s members are inferred from `FEScript`'s track array construction.
`FEEventList` is the symbol-backed class of the count and pointer at `FEScript+0x24`;
`FEEvent.h` models its twelve-byte entries as message, target and time, inferred
from `IssueScriptMessages`. This replaces the earlier descriptive `FEScriptEventList` view.
`FERefList::GetHead` is inline, recursive through a reference, which is why it has an out-of-line copy.

`CPauseMenu` derives from `CUIObject` (tables at `_vt.10CPauseMenu` and `_vt.9CUIObject`); `PauseMenu.h` holds the
members its methods touch. `FEListBox` holds rows and columns of 48-byte cells; the meanings of most cell
members are not known. `FEPackageReader` reads little-endian chunk files; its shared view now includes
object-reading state, list-box indices, type sizes, referenced libraries and message targets.
The package batch records sentinel reads and other format assumptions that remain unchecked
by the original routines.

`FEObject` derives from `FEMinNode`, not `FENode`: its constructor stores the minimal node's table directly,
and its name and hash sit at `+0x14` and `+0x10`, with a GUID from `FEngine::SysGUID` at `+0xc`. Its flag
word at `+0x1c`, resource fields at `+0x22` to `+0x28`, data block at `+0x2c`, response and script lists
at `+0x34` and `+0x44`, and current script at `+0x54` are verified by its methods and `PackageHandler`'s.
`FEMessageNode` and `FEPackageCommand` are the queued messages and package commands; `FEngine` holds
them at `+0x4128` and `+0x4138`. The game interface slots named in `ShellManager.h` follow the calls that
use them; `CanUnloadPackages` is a descriptive name, from its one call. Its data comes from the file-local
pool `ObjDataPool`.

Not yet exact: `Close` (FEObject.cpp, a float range test), `GetStringLength` (register allocation), `FEColor::operator-` (load order),
`ShellManager::RenderObjectList`, `RecallPackageMarker`, `RecordPackageMarker` and the
`PackageHandler` object-list index functions.

### List and object lifetimes

The contiguous function range from `0x80277fb8` through `0x80278d63` has
41 verified bodies. These include the list operations, callback searches,
pool cleanup, clones, assignment operators and the four-pass depth sort.
This is an address range in the final image. Header boundaries here let
the compiler emit individual inline bodies and make no claim about original
translation units.

- `FEObjectSorter<1024>::SortObjects` visits bytes 3, 2, 1 and 0 of each
  stored depth word. Each counting pass walks the input in order. Equal keys
  retain insertion order. It sorts unsigned bit patterns, including the sign
  bit, and trusts the caller's count.
- A pool unlinks all free entries before the list and embedded array are
  destroyed. The three explicit instantiations have 256 key nodes, 64 message
  responses and 32 scripts. A reference list purges only when it owns its
  nodes. Hash and GUID callbacks stop on the first matching object.
- The image clone and cleanup paths establish the intermediate `FEImage`
  table for both `FEAnimImage` and `FEColoredImage`. The copy constructor
  copies the word at `+0x58` before the final object is returned. The colored
  image data initializer uses zero vectors, an identity quaternion and four
  zero texture coordinates. Four empty constructor iterations suggest corner
  colors. Their type and the complete allocation size remain inferred.
- The native compiler supplies six implicit destructor bodies in their own
  [linkonce sections](Progress.md#native-sn-destructor-sections). Other inline
  definitions remain available to their callers while dedicated units emit
  the copies found in the image. Only complete named functions count.

The preceding bounded `CopyString<short>` is a separate comparison. It
reserves room for a terminator when the capacity is nonzero, including
when the input pointer is null. The halfword load and loop tests differ.
The bounded copy scores 42.160000% in objdiff.
The original and compiled PowerPC fixtures exercise null pointers,
truncation and high-bit characters. The fixtures also check stable depth
order, group cleanup and all 256 key-node destructor calls with stubbed
external methods.

### FELocalizer

`FELocalizer` and `FELocalString` hold localized strings as a table of 28-byte records keyed by the upper-case
label hash, each with one `FEWideString` per language. Class and method names are symbols; member names are
inferred from use. Verified: `ReadLocaleData` parses `[HEADER]`, a `Languages` line, `[LABEL]`, `[PLATFORM]`,
`[COMMENT]`, `[FLAGS]` and `[MAX_SIZE]` records; `SetSize` ignores its argument. Inferred: `storeLabels`.

The unit's helpers `FECopyString`, `ItoA` and the rest are private symbols of the original file `FELocalizer.cpp`,
which the symbol table names beside them and which the DWI labels in `SetNumLanguages`, `AllocStrings` and
`SetString` repeat as `source/FEngine/FELocalizer.cpp`. The fragments that call them record that file. The helpers
include `ReadLocaleData` and [`ReadString`](research/feng-packages.md), which now both
link exactly. The package and lifecycle notes above describe the verification limits.

### FEPackageReader

`FEPackageReader` builds an `FEPackage` from a package file whose values are little-endian. Verified: the chunk
identifiers tested in `ReadHeaderChunk`, `ReadResourceChunk` and `ReadObjectChunk`, the header version check, the
DWI labels, and the sizes `CreateObject` allocates for each object type. Inferred: reader member names, and the
`FEngElements.h` constructors that take a type, from the store to `FEObject::type` repeated before the reader's own
store. `FEngine::LoadPackage`, `FENode` and the object tag readers use the same classes. `FECodeListBox` derives from `FEObject`, not `FEListBox`: its constructor calls `FEObject`'s directly.

### FECodeListBox and rendering

`FECodeListBox` is a 196-byte `FEObject`, per `CreateObject` and `Clone`; member names come from use and are inferred.
`FEngine::RenderGroup` walks children with a world and combined matrix; `FEObjectSorter<1024>` is a symbol, its second
array is inferred from the size of the space before `messageQueue`.

### Package handlers

The [menu event notes](research/frontend-menu-events.md) cover level selection,
movie playback, profile scans, save slots and multiplayer options. They also
identify the two profile methods that remain comparison-only.

Each shell screen is a `PackageHandler` subclass; class names, tables and method names are symbols, and `PackageHandlers.h`
declares only the members their reconstructed methods touch. The base table's slots are the destructor, `Init`, `HandleTick`,
the pure `HandleEvent` and `HandleSoundEvent`, as dumped from `_vt.14PackageHandler`. A handler's `HandleEvent` compares the
event against upper-case hashes of the script's message names. `PackageHandlers.h` uses `#pragma interface` so that the tables
and implicit destructors, which sit elsewhere in the image, stay external to these units.

Verified: the message and object names and the control flow of the reconstructed handlers. Inferred: `buttonHashes`,
`unknown_18c0`, the language table layout
and `quadrantUsed` are named from use, and `quadrantUsed` is only tested for being clear.

`ShellFactory::CreatePackageHandler` compares the package name against one line per screen; the DWI label on each
allocation gives that line's number in `source/UserInterface/shellFactory.cpp`, which is why the macro takes it as an argument.
Allocation sizes there are the evidence for the handler sizes in `PackageHandlers.h`; members with no reader stay `unknown_`.
`VolumeKnobs.h`'s `CSliderVector` is a descriptive name for the twelve-byte vectors the factory's inline constructors zero.
The `HandleSoundEvent` methods, which use function-local statics with `.bss` guards, are described in the
[menu event notes](research/frontend-menu-events.md).

`SMPSetup` in `GameSettingsViews.h` views the multiplayer setup block at `+0x3201c`: screens update its flag word through an
address register pointing at the block, which a direct member access does not produce, so the block is one object in the
original. `SCoreGameSettings` keeps naming its members separately until it is restructured. `SControllerPrefs` is the
twelve bytes `HandlerControllerOptions` copies whole, with fields named for the buttons tied to them; `g_cheats`' words are
`bool`s, as the unnormalized returns and `xori` in `HandlerBonusOptions` show.

Not yet exact: `HandlerPauseBriefingOverlay::HandleEvent` and `HandlerPauseOutro::HandleEvent` (address registers),
`HandlerLoadGame::OnAccept` (register allocation), `HandlerNameEntry::HandleEvent` (two copies) and
`HandlerBonusOptions::HandleEvent`.

The handlers' smaller methods follow the same layout. `HandlerVirtualKeyboard`'s two extra table slots return its string and
its length, which is why `ClearStringField` and `AddLetterToString` call through the table. `HandlerStatsScreen`'s
`specialPearlStats` is named after `CheckToSeeIfSpecialPearlStatsAreNeeded`, the only method that sets it.

The handlers that scan memory cards derive from `CMemoryCard::ScanTask` as well, so `+0x50` holds its table and their members start
at `+0x54`. Each `Execute` copies a file's name and size into a table of `SProfileScanEntry`, whose name is inferred;
`HandlerCoopProfile`'s copy leaves the terminator to the zeroed table. `HandlerProfileSelect` keeps its table in the object, the others
in a static. `keyboardAllowsEmpty` in `ShellManager` is inferred from `HandlerOnlineKeyboard`, which rejects an empty string only while it
is clear.

`HandlerCustomController`'s `controllerFunctionNames`, `controllerKeyNames`, `analogKeyNames`, `analogStickNames` and
`analogEquivalence` are symbols; the members of their entries (`SFunctionNames`, `SKeyName`, `SAnalogEquivalence`) are named from
the lookups. `HandlerMPGameGlobalOptions` derives from `HandlerMPGameOptions`, since its `Init` calls that class's directly and its
own member follows the base's 92 bytes.

`CFengInterface` is the plain FEng game interface: its virtual table in the image names every `FEGameInterface` slot, so the base class
in `ShellManager.h` now carries those names. `SFengRenderContext`, `SFengColor` and their members are inferred from
`GenerateRenderContext` and `GetContextTransform`; the object's color bytes come in blue, green, red, alpha order. `uiObjects` is the
tree its symbols name, wrapped in `CUIObjectSet` because the project has no `<set>`. `FEObjectKind` names the object types by what
`RenderObject` does with each, and its range comes from that switch: the tree omits the test for the top value, which the compiler only
does when an enum's range ends there. `FEObjData::pivot` and `position` were the wrong way round: `FEngine::RenderGroup` rotates about
the first, and `GenerateXformMatrix` translates by the second.

Not yet exact: `CFengInterface::NotificationMessage` and `NotifySoundMessage`, where the iterator's end stays in a register.

`CSaveGamePopup` screens are `CUIObject`s run from inside the save and load flow; the virtual tables name `Update`, `Draw` and the event slots.
`CMemoryCardPopup`'s and the other popups' member names are inferred from their methods. `SoundAliasEvent`'s `SetAlias` helper in these units is
local to them: the alias store goes through a reference, as its inline body shows. `CMemoryCardPopup::OnPush` shares its empty string with the
constructor across `OnUIEvent`, which needs a guarded static, and `Display` and `SetString` take a pointer the source spelling for which
is unknown (`PCUw`). The save-flow follow-up below now provides an explicitly
labeled 16-bit pointer boundary for the exact `CMemoryCard::Display` forwarder;
the [save-popup follow-up](research/save-popups.md) supplies the popup text
implementations as measured partials and consolidates the constructor, guarded
UI handler, sound handler and OnPush as one exact unit.

`ShellManager::handlers` maps packages to their handlers. Only the units that touch it include `ShellHandlerMap.h` first, which gives the member
its real type; the rest see sixteen bytes, so they build without the container headers. `updateOnce` is named from `Process`, which runs one engine
update and returns to the factory and loader while it is set.

The [screen-event and co-op helper follow-up](research/frontend-screens.md)
maintains 24 more functions, including partial screen handlers and three exact
fragments. It documents private cache/guard symbols, complete string-pool
ownership, controller masks, keyboard cursor access and isolated behavior tests.

## Popup, settings and rendering follow-up

The [popup and list evidence](research/frontend-popup-list.md) records 24 further
functions, complete data ownership and isolated original/native tests. Popup
lifecycle, ticking, event forwarding, duplicate-favorite removal and the five
shell render-context functions were exact in that batch. The settings restoration/serialization,
notification and menu paths it left partial now match too. The popup allocation
establishes a CFengInterface extent of `0x18a0`. The purpose of the last
`0x1c` bytes remains unknown.

The [save-flow and GameCube memory-card follow-up](research/save-flow.md) extends
these popup interfaces into startup, save/load, CRC checks and card messages. It
records virtual-slot evidence, the 16-bit display boundary and isolated original/
native behavior tests for eight exact functions and 17 measured partials.

The [save-popup and card-start batch](research/save-popups.md) adds 21 functions
for text entry, language selection, card startup, visible scans, popup stacking
and frame rendering. It records 13 exact functions, eight partials, static-guard
ownership checks and isolated original/native PowerPC tests.

## Shell movies, localization and multiplayer menus

[`PlayMovie`](../src/frontend/shellManager.cpp) checks for a shell level
before replacing the existing path extension with `.MAD`. The path changes in
place even if the file is missing. A successful file lookup enables the optional
sound pause and starts the movie. The profile flag at `+44` gates subtitles.
For the demo entry the shell also checks SKU 1 and excludes language values 0
and 1. The input callback polls codes 112 and 119 on each device and returns
false at the first press. A boolean return from the path overload is inferred
from its failure exits and the movie player's result.

[Shell startup and localization](research/frontend-shell-state.md) cover render context lifetime, pause-loop transitions, controller restoration and recursive label updates.
[`InitLocalizer`](../src/frontend/shellManagerScreens.cpp) loads
`Global@<language>@<file>` only for an empty string table. It releases the forced
load lock before asking the localizer to read the buffer and closes the buffer
even when parsing fails. [`PlayShellSound`](../src/frontend/shellManagerScreens.cpp)
uses individual aliases in the shell and groups the same supported event codes
under `MenuSelect` and `Pause` outside it. Codes 12 and 13 send no event.

[`DoMPJoinScreenUpdate`](../src/frontend/shellManagerScreens.cpp) pushes a join
package for an active port without one and pops the package for a port that went
inactive. The byte at `+0x3bd5` tracks these pushes and pops. The join and waiting
package names belong to the 88-byte literal pool at `0x802ae3ec`, emitted by the
seventeen adjacent `shellManager.cpp` functions built from that source.

In `handlerMPBots.cpp`, [`MoveMe`](../src/frontend/handlerMPBots.cpp) wraps a
four-column, three-row grid, skips occupied cells and treats the last row as a
shared selection. Leaving that row assumes a free destination exists.
[`WhichFlag`](../src/frontend/handlerMPBots.cpp) uses the file's own
64-byte `temp` buffer to find a flag by letter and tests the active script
against `Show`. Its eight-byte literal is separate from the format string.
The [bot child event handler](research/frontend-mp-bots.md) builds separately
from the parent menu and its shifted child initializer.

[Isolated PowerPC tests](../tests/test_character_and_shell.py) use deterministic
input, package, file, movie and sound callbacks. They verify decisions and state
changes. They do not exercise playback or controller hardware.

## Shell resources and drawing

This AI-assisted follow-up uses the GR8E69 symbols, code and data and the
project's existing FEng and STLport declarations. The build uses the same
ProDG 3.8.1 profile as the neighboring fragments. Source fragment boundaries
and the names of fields and inline helpers are reconstruction choices.

| Original entry | Verified functions | Newly linked code bytes |
| --- | ---: | ---: |
| `0x80182d5c` ShellLoader lifecycle, packages and resource caches | 11 | 3,124 |
| `0x801801d0` ShellManager contexts, list traversal and object dispatch | 5 | 1,172 |
| `0x80180664` ShellManager image rendering | 1 | 1,084 |
| `0x8017d348` CFengInterface simple images, textured images and text | 3 | 1,812 |
| `0x80187050` PackageHandler destructor | 1 | 52 |

The [loader](../src/frontend/shellLoader.cpp) gets its big-file pointer from
`TLT_GetPauseBigFile`. It removes the directory prefix through the last
backslash, changes the extension at the first dot and uses the resulting name
as the cache key. The two 16-byte maps start at offsets 4 and 20. Their erase
and insertion symbols identify the string keys and the `CFont *` and
`CSprite *` values. Shutdown deletes fonts first, then sprites, and clears
both maps. Releasing one package's requests leaves the caches intact.
The font loader writes a flag to the request's data word on both hits and
misses. In video mode 1, the first eight bytes of the name must equal
`FEFont12` to set it. The object receives the flag at `+0x28`. The integer
return type of `LoadPackage` preserves the pointer bits observed by its caller.

The [five previously partial functions](../src/frontend/shellManager.cpp)
now match with the rotation copied out of the temporary before it is cleared
for the identity translation. The list is drawn from the highest index to
zero. Both image renderers transform the same four corners, modulate the
integer BGRA channels by any parent context and submit packed RGBA colors.
The two view transforms are at `+0x20` and `+0x60`. Textured image data adds
four UV endpoints at `+0x44` through `+0x50`. The interfaces differ for
untextured images. CFengInterface submits 24-byte vertices to `DrawPolyNoTex`
without a sprite argument. ShellManager constructs a temporary sprite.
The variadic call view of `memset` reflects the CR1 clear at these sites.

`GenerateXformMatrix` moved from `frontend_FengInterface` into the following
fragment with its four-byte constant. This keeps the aligned double in the
image renderer's constant pool at the target address. Its 128 code bytes
were already counted. The two fragments own adjacent data ranges starting at
`0x802ad7a4` and `0x802ad850`. The text renderer's constants follow at
`0x802ad8a0`. The destructor's complete 56-byte weak table at `0x802eb0f0`
also matches. Data adds no executable progress.

`RenderSimpleImage` at `0x80180e14` matches all 824 bytes and its 32-byte
constant pool. A reference to the local sprite preserves the setup order for
the first two arguments to `DrawQuadNoTex`.

`RenderString` at `0x80180aa0` matches all 884 bytes. Its loads need the render
contexts to be aligned more strictly than a float. The declared 32 bytes are
inferred from their 96-byte stride, both array offsets and the address and size
of `g_Shell`. The shell uses the input Z
coordinate, clamps the tinted channels and consults the font flag before
applying the width correction. CFengInterface starts at Z zero and always
applies that correction in mode 1.

[Isolated PowerPC tests](../tests/test_shell_resources.py) compare the
original and native fragments with stubbed services. They cover cache
reuse and shutdown, both video modes, missing sprites, UV order, parent
tint, text coordinates, justification and scale. They do not exercise the
graphics hardware or verify an in-game frame.

## Game Boy Advance link

The game-side link spans three file records in GR8E69. The Dolphin GBA
library handles lower-level device operations. The protocol names and
field meanings below describe the observed accesses.

- `GBALink.cpp` initializes outside the shell. For mission 1, levels 1–11,
  it uses the level minus one as a map number. Up to four player positions
  define 320 by 480 rectangles with inclusive edges. The update lists the
  players first, then nearby soldiers (icon 12 for team 1, 13 otherwise)
  and static objects with a positive icon word at +0x2f0. It stops at 64
  entries. Coordinates scale by eight before conversion to signed shorts.
  The direction calculation uses the local +Y vector, its guard and
  the PI constant to quantize the heading.
- `ObjectList.cpp` emits two words per slot, including slots whose type
  was cleared. Each high byte contains the type plus 64. The middle 16
  bits carry X then Y. The first low byte combines the packet counter and
  map number. The second combines direction and the four-bit result of
  `CalcCrc`. The [packet writer](../src/game/ObjectList.cpp) advances
  a word index by two for each object. Its 260 bytes link in the same
  unit as the six existing helpers.
- `GBA.cpp` uses four 628-byte thread records, each with a one-message
  queue. The open path accepts the version word or `0x424f524b`, reads a
  32-byte context and checks the session. The polling loop copies 512
  bytes into a linked channel and queues command 10. The 1,600-byte
  [worker](../src/game/GBA.cpp) probes the device, retries opens
  and sends 128 words after the command and acknowledgement. It converts
  milliseconds to ticks using the bus clock divided by four and then
  by 1,000. Binding the clock to the SDK address `0x800000f8` with
  ProDG's `address` attribute reproduces the retry loads without
  allocating storage. The name comes from SDK symbols in other units.
  The thread, context, pad and buffer storage remain in the original
  image.

[PowerPC probes](../tests/test_gba_link.py) compare the original and
compiled code across map edges, capacity, packet contents, version and
session checks, queueing and a complete transfer. Reset and probe tests
check the timeout boundary and the next tick across a low-word rollover
at two clock rates. The probes stub the scene, OS and device calls.
Hardware behavior is untested.

## Loading screen filenames

The remaining `LoadImage.cpp` routines cover 0x8005afe4 through 0x8005b6d4
(exclusive). `LoadGameConfigFile` rounds the length of `data/game.cfg` to
32 bytes. The original short-read branch returns null after closing the
file and leaves the allocation unreleased. The successful path in the
filename routine calls the scalar delete entry point for that buffer.

`GetSkuType` parses the mutable disc buffer in place. It looks for a
case-insensitive `[game]` section, then searches for lowercase `sku` and
copies 40 bytes before looking for CRLF. This assumes the game's padded
input and is unsuitable for arbitrary configuration files. The cached
multi-language SKU selects the Italian and Spanish loading directories
for language indices 3 and 2. After formatting, the path is lowercased,
slashes are normalized and the first `.bmp` is changed to `.gsh`.
[PowerPC probes](../tests/test_load_image.py) check read failures,
alignment, all eight SKU values and representative paths using stubbed
DVD and string calls.

## Default game interface

Eight adjacent [FEGameInterface callbacks](../include/game/ShellManager.h) match at
`0x8028c8b8`. They are inline; `FengInterface.cpp` is the first file to emit them. The default draw loop walks eight-byte entries in
reverse and calls the virtual slot at `+120` with the entry's object pointer.
The empty list makes no calls. The point query, library unload and cell
setter return zero. The setter's integer return type is inferred from its
explicit return value. The warning, pointer and update hooks return
immediately. The [menu destructor notes](research/menu-destructors.md)
document the co-op split-screen inheritance and additional native tables.
