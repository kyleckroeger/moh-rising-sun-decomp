# Shell initialization and localization

AI-assisted GR8E69 reconstructions follow observed memory accesses and
calls. The names of previously unknown fields remain provisional.

The constructors for `CFengInterface` at `0x8017c5e4` and `ShellManager` at
`0x8017ef3c` each create 64 render contexts at a stride of 96 bytes. Both
use the screen dimensions and authored dimensions for scale and origin.
The shell builds identity transforms and white colors for all 64 entries.
The interface first copies the screen dimensions and initializes just
the first transform and color, leaving the other colors zero.

The vtables at `0x802eaeb0` and `0x802eb008` share their interface through
`DebugMessageEndUpdate`, followed by each class's own virtual destructor.
The model keeps those destructors in the derived classes. At `0x8017f14c`
the shell shuts down and destroys its movie settings before deleting its
map. The interface destructor at `0x8017dacc` releases its UI set. Both
free their tree sentinel and use the low destructor flag bit to decide
whether to release the enclosing object.

`ShellManager::Startup` at `0x8017f1f4` builds the authored screen transform
and allocates the engine, factory, loader, localizer and unplugged-controller
object. It selects shell or pause localization and restores input ownership
when the shell follows multiplayer. The saved player view begins at
`+0x32024`, has a 20-byte stride and reads the port at byte 15. A separate
profile-index lookup selects players in co-op. The active mask is stored at
`+0x321e5`. A requested screen is pushed last with mask 255.

`LocalizeObjects` at `0x80181608` descends into type-5 groups, translates type-2
fields and sets the refresh flag `0x00400000`. The null-field diagnostic inside
the traversal and the missing-label fallthrough both survive in the original
code. Callers must supply valid objects and labels. `MoveShellCamera` at
`0x80181170` sends event 341 through the first player's script pointer.

The `CUnplugged` methods at `0x8017c5a0` and the `ShellFactory` constructor,
destructor, startup and process methods at `0x80183990` are intentionally
small. The symbols and deleting-destructor branches establish their
boundaries. `PackageHandler::Init` at `0x80187084` copies the supplied name
into the field at byte 12, assuming it fits.

At `0x8017e2a8`, `CPauseMenu::DoGameloop` saves and sets the paused flag,
then services input, sound, menu events and orthographic drawing while
the word at `+4` is nonzero. It advances the shell five times by 20 ticks
before resetting an existing screen. If that screen is absent, the fallback
reset runs only once. Every frame also processes the integer part of
`g_frameDel * 20`. The loop restores the old pause flag on exit.

The [sound helper](../../include/game/FrameSound.h) shares the game loop's
critical section and samples CPU use every 20 sound updates. The native
pause unit includes the following UI, sound and unplugged-controller
handlers. This keeps the double conversion constants and `PauseButton`
in the same read-only section, with the earlier single-precision tick
multiplier at `0x802adbac`.

[Original and native PowerPC runs](../../tests/test_movie_shell.py) exercise
context setup, tree cleanup, controller restoration, package push order,
nested label replacement and two-frame pause transitions.
The tests stub external input, loader and localization calls.

## Co-op disconnects

Two guarded comparisons cover the remaining join-screen disconnect paths.

* `DoCoopJoinScreenUpdate` at `0x801822dc` checks the split package and
  two occupied controller slots. A disconnected port can match a waiting
  package by both hash and group ID. Unjoining precedes the notification.
  The 352-byte target measures 91.47% similarity. The compiler hoists
  different global and per-player addresses.
* `DoCoopUnjoin` at `0x8018265c` resolves port -1 from the control mask.
  It clears the appropriate quadrant, resets the join record and removes
  the old mask. With one other player, the current package claims the
  remaining ports. With none, it looks up the other join or waiting
  package and assigns the original `0xaf` and `0xb0` masks by side.
  The 456-byte target measures 90.57% similarity. Indexed stores and the
  control flow around package lookup still differ.

The four names at `0x802ae3ec` occupy the complete 68-byte literal pool
also emitted by `compare_shell_control_masks`. Both comparisons declare
that owner and the two exact units that supply portions of the same pool.
The waiting hash and guard resolve under `shellManager.cpp` at file index
1580. The tests in `tests/test_frontend_screens.py` compare original and
candidate package state and call order for missing, active and disconnected
controllers, one or two participating players and absent packages.
