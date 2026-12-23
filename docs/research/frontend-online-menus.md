# Online menus and ListBox

These AI-assisted reconstructions use the pinned GR8E69 PowerPC symbols,
instructions, strings and native relocations. The shared ProDG 3.8.1 profile
reproduces the exact fragments. The original compiler version remains unknown.

## Online options and favorites

- `HandlerOnlineNetConfWarning::HandleEvent` selects mission 4 and level 1,
  clears the multiplayer start bit at settings +0x32074 and sets one player.
  The network utility method itself remains the original empty stub.
- `HandlerOnlineOptions::HandleEvent` reads two skin indices from profile
  +0xc4e1 and +0xc4e2. The two 15-entry portrait tables switch sides when
  both indices select the same side. The unlocked-skin search remains external.
- `HandlerOnlineFavorites::HandleEvent` and `ToggleAddButton` share the two
  button literals. The handler clears 16 names before writing back the rows.
  Profile +0xc3c0 contains a 17-byte online name followed by 16 more 17-byte
  slots. The online menu assumes the keyboard respects the field length.
- `ListBox::SetRowScript` checks the row and all 32 field names. `CountRows`
  probes the first field of successive rows, measuring columns from row zero.
  The formatted narrow-column warning has no observed consumer.

## Controller assignment

`HandlerNameEntry::HandleEvent` at `0x80190df8` matches all 1,092 bytes.
It uses the [joined-controller loop](frontend-mp-options.md#controller-loops)
to handle sparse controller masks.

`ListBox::Update` at `0x80186168` matches all 812 bytes. The first
width check enters the truncation loop on an unordered result. A
subsequent unordered result ends the loop. The script unit owns the
shared field name and ellipsis literals.

Name entry retains the original menu's use of a keyboard string as a format
string. Its input restrictions have not been established. ListBox assumes that
the column fits an ellipsis and that source strings fit the local buffers.
These are observations about the target, not general-purpose text utilities.

[Isolated PowerPC tests](../../tests/test_frontend_online_menus.py) exercise
online setup, opposing skin selection, favorites writeback, sparse controller
masks and truncation with stubbed UI and font calls. They do not exercise a
network service.
