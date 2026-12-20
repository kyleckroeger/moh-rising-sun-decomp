# Co-op profile selection

The GR8E69 `handlerCoopProfile.cpp` file contains two adjacent methods
that share the Device Changed string. They compile together with the
existing frontend ProDG 3.8.1 profile. The AI-assisted reconstruction
uses the target's card interface, scan callback and package layout.

The tick method at `0x80194464` updates device state without forcing a
refresh. A change triggers a message to the handler. The hash cache
and initialization guard retain their original file-local bindings.

The event handler at `0x801944dc` forces an update on Setup Menu. For
each available device it passes its `CMemoryCard::ScanTask` subobject
at `+0x50` to `ScanVisibly`. The match against the current player's
name sets the selection to one before the matching entry. The first
Next Profile action advances it to the matching profile. The two
selection events wrap at the ends of the list. The Device Changed
event itself falls through to the return without another scan.

Loading uses the selected index for `GetProfile` and the scanned
name and word at entry offset `+0x0c` for `Load`. Choosing a profile
uses the control mask at `+0x58` to select a player-specific waiting
screen. These field names are inferred from the existing setup and
scan methods.

[PowerPC checks](../../tests/test_frontend_coop_profile.py) compare
the original and native implementations with stubbed card and UI calls.
They cover cold and warm caches, scan dispatch, selection wraparound,
loading and the second player's waiting screen.

The [level, movie and save menu notes](frontend-menu-events.md) cover related
single-player and multiplayer profile handlers, including their separate
keyboard state, card-change caches and comparison boundaries.
