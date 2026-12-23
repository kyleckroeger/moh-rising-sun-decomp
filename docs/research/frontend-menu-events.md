# Level, movie and save menus

These AI-assisted reconstructions use the pinned GR8E69 executable, its
file-scoped symbols and the existing frontend ProDG 3.8.1 profile. The
event names and literal order come from the target. Field names reflect
observed uses. Each screen keeps its own hash and guard storage, including
separate caches for identical text. The old compiler symbol labels on
declarations identify storage and calling interfaces.

## Level and movie selection

`HandlerLevelMenu::HandleEvent` at `0x80192520` recognizes both single-player
and co-op package names. Launch checks the applicable mission on the current
disc before changing the next level. A failed swap queues `Enable_All_Inputs`.
All four extra features map selection 11 to movie 1.

`HandlerMovieMenu::HandleEvent` at `0x80193268` checks film canister bits
for interviews and animatics, and level completion for histories and letters.
The setup loop writes nine availability words starting at `+0x54`. The
ten-button display pass reads one more word at `+0x78`, also the first
button hash. The two views share storage.

Play All pauses sound once and skips entry 6. A failed movie breaks the
loop before restoring the saved language flag. Sound still resumes. This
branch and the forwarding call in [shell_playmovie.cpp](../../src/frontend/shell_playmovie.cpp)
support a boolean result for both movie overloads.

## Profiles and save slots

The single-player and multiplayer ticks return to selection mode, update
card devices and queue Device Changed on a transition. The single-player
event handler at `0x8018f4f4` scans available cards on setup, removes
entries for ejected cards, scans new cards and rebuilds six profile groups.
The multiplayer variant has two groups. The entry word at `+0x0c` supplies
the device number when loading. Separate file-local symbols preserve each
screen's keyboard state.

`HandlerSaveSlotBase::HandleEvent` at `0x80199904` combines a visible
selection from 0 through 3 with a window offset from 0 through 16.
`Refresh` at `0x8019a040` fills the four labels from the level and save
point IDs, then checks all twenty slots for the Empty or Not Empty event.
The load path distinguishes an incompatible mission from a valid save.

The event, refresh and validity fragments now build alongside
`HandleSoundEvent` at `0x8019a6c0`. The combined `handler_slot_events` unit
emits the three shared confirmation package names once. Its 400-byte pool
ends at the slot initializer's first label, `0x802b52f8`. The sound handler
checks DrumBack and Pad_Back before the current package. Overwrite prompts
require Button_Highlight for sound 10. Invalid-load and confirm-load prompts
do not. All four base callbacks at `0x8019aa20` are empty in the target.

`HandlerSaveSlotSelect::OnAccept` at `0x8019aaf0` selects player zero in
single player. Co-op uses the opposite of the top-player test. Multiplayer
counts joined controller ports before the selected one, falling back to
the package's mask if no joined port matches. It stores the selected slot
before switching to SaveProfile. The guarded comparison produces 240 bytes,
11 different bytes in the controller loop and 98.42% objdiff similarity.
The three adjacent exact functions supply the original string pool context.

`tests/test_frontend_menu_events.py` covers cold and warm event caches,
package matching, slot boundaries, hidden saves and the player argument
passed into the storage call. It intercepts save and package-swap calls.

`HandlerSaveProfile::SetDeviceText` at `0x8019af9c` uses device names and
status strings for a valid device. Index `0xbad` selects message 1137 and
clears the space display. Both arrows use the result of the availability
scan. The three package string setters update the text object at `+0x60`
and set flag `0x400000`. The `PCUw` overload reads 16-bit code units.

## Multiplayer settings

Duplicate player names gain numbered suffixes, including the first entry
once a duplicate appears. The displayed base is capped at eight characters
when a suffix is present. The four records each have a 12-byte name field
and one suffix word.

`SetOptionsProperties` at `0x8018c6fc` reads time and score from the first
player slot. For a nonzero time limit it first writes the score into the
time field, then overwrites that field with the time. Shared labels retain
their original locations in the screen's string pool.
`HandlerMPGameGlobalOptions::HandleEvent` at `0x8018cb38` saves the
friendly-fire and team settings from masks `0x80000000` and `0x01000000`
at profile block offset `0x32074`. The team field uses signed bit extraction.
The existing whole-word view remains available to collision code.

## Comparison boundaries and checks

`HandlerMPProfile::HandleEvent` at `0x8018a550` matches all 2,884 bytes
with the existing ProDG 3.8.1 profile. The tick and event methods each
initialize a separate function-local `Device Changed` hash. Defining
the event hashes as `static const unsigned long` lets the compiler
schedule the Load Wait read after it prepares the pending-load flag.
With mutable hashes those two instructions trade places. Both variants
use the same hash values.

A local `static FEWideString` now supplies the shared card label. ProDG
generates its once-only initialization and `__tcf_0` teardown. The unit
verifies 140 bytes of BSS at `0x803e837c`, including all 16 hash and guard
pairs, the eight-byte label and its guard. The multiplayer-load test
checks both the initial selection and a repeat while loading.

`HandlerSaveProfile::HandleTick` at `0x8019b160` compiles eight bytes
shorter. The player-mask loop uses different registers, and the inserted
device scan and its update branch have different block placement.

[Isolated PowerPC tests](../../tests/test_frontend_menu_events.py) run
the original and native functions against the same expectations. Cases
include early playback failure, changes in card state, a pending multiplayer
load, slot boundaries, hidden saves, duplicate names and option bits.
The tests stub external UI, audio and device calls. They do not validate
actual playback, controller hardware or card I/O.

## Team balance

`HandlerMPGameOptions::BalanceTeam` at `0x8018b978` uses the same 20-byte
menu player view as the multiplayer setup screen. It leaves an existing
split intact for two or three players. Four players require equal counts.
When rebalancing, it visits the larger side's entries in order and changes
both team and skin. Side zero uses skin 6, side one uses skin 25.
The 396-byte guarded comparison also emits 396 bytes and scores 93.87%
similarity. The initial counting loop and register assignment still differ.
`tests/test_frontend_screens.py` checks all 31 binary team assignments
with zero through four players and compares the resulting settings bytes.
