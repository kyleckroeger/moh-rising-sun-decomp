# Controller, HUD and map screens

These AI-assisted reconstructions use the GR8E69 executable, its file-local
symbols and the existing screen and settings views. The units use the
frontend ProDG 3.8.1 profile. The file-local event hashes and initialization
guards keep their original bindings.

## Custom controls

The event handler at `0x80191260`, `UpdateOneButtonUI` at `0x801915d0`,
the five existing key helpers and `UpdateAllUIButtons` at `0x80191d60`
form one continuous range in `handlerCustomController.cpp`. Both UI
methods use the same Show literal at `0x802b2d64`. Compiling them with
the intervening helpers gives a single matching read-only section.

The settings calls transfer fourteen shorts at handler offset `+0x50`.
The following word at `+0x6c` is a profile index. Each 24-byte entry of
`controllerFunctionNames` contains the button name, the group or text
object to update, and the indicator name at offsets `+8`, `+12` and `+16`.
These names are inferred from the event and object lookups.

The final entry selects one of four stick layouts. The first four shorts
of the key table, in memory order, distinguish the layouts.

| Layout | Keys |
| --- | --- |
| 0 | 18, 16, 15, 17 |
| 1 | 16, 18, 17, 15 |
| 2 | 18, 16, 17, 15 |
| 3 | 16, 18, 15, 17 |

The original still checks for conflicts and returns the result. Both arms
of the per-key indicator branch select Show, and both final display paths
in the full refresh hide Config Invalid text in the shell. These repeated
branches preserve the observed behavior and native code.

## Layout and HUD

`HandlerControllerLayout` constructs five button hashes at `0x80192cdc`.
The handler at `0x80192d9c` disables Preset 4. Temporary selection writes
the setting while leaving the saved selection alone. Confirmation updates
both layout fields. Revert looks up the restored selection and moves the
current button back to it.

`HandlerHUDPreferences::HandleEvent` at `0x8019709c` gets crosshairs from
the controller preferences for the mapped profile. It reads HUD mode from
the player-indexed profile. Confirmation outside the shell also updates
the player's live HUD field at `+0x1c18`. The setup and confirm paths
follow the existing controller options and HUD initialization code.

## Map overlay

The handler at `0x80196210` follows the signed bytes of the file-local
`s_nextLevel` table in `handlerMapOverlay.cpp`. The route is 1, 11, 2, 3,
4, 5, 7, 8 and 9. Co-op clears entry 8 so the route ends there. Each event
rewrites this entry, including when the player returns to solo play.

[PowerPC checks](../../tests/test_frontend_option_handlers.py) exercise
the original and native units with stubbed external services. They cover
map transitions, separate HUD and crosshairs indexing, layout selection
and rollback, and all four stick configurations with both conflict results.
