# In-game popup rendering and timing

This AI-assisted reconstruction uses GR8E69's own symbols, call sites, constant
references and PowerPC control flow. The separate
[placement routine](frontend-popup-display.md) establishes the five rows of
four 80-byte records and the transition from property 1 to 4, 2 to 5 and 3 to 6.

The loop at `0x80178cb0` ends at `GetOldest` (`0x80179a68`). The
`pum_loop` unit matches all 3,512 code bytes plus its 64-byte constant pool
at `0x802ad260` using the existing ProDG 3.8.1 sprite build settings.
The two scale factors and split cache resolve in the original
`pumhandler.cpp` file scope. Field names describe observed behavior.

* The first background counts active row-4 messages by viewport. Negative
  viewport IDs count for every view. The subtitle background instead counts
  all active row-1 messages. Letterboxing and the upper half of a horizontal
  split suppress that second background.
* The split test uses mask `0x10000000` at profile offset `0x32074`. A
  change calls `Clear` before rereading a signed one-bit value into
  `LocalCoopVerticalSplit`. A set bit therefore stores -1. The shared
  settings declaration divides an existing unknown field without moving
  its neighbors.
* Property 1 draws enabled entries. The row-1 branch uses a separate font
  and the message's RGB. Other placements use the newest row-4 index and
  the per-view message ID to choose a shade. Property 4 scrolls even when
  drawing is disabled. Properties 5 and 6 only reach the timer path here.
* The multiplayer pause gate exits before layout. In single player, pause
  leaves drawing active but skips the timer path. An expired or unordered
  timer calls `Reset` and still receives `UpdateDisplayTime` on this pass.

`tests/test_popup_loop.py` compares original and linked PowerPC traces
with synthetic records, viewport and font state. It exercises split changes,
clipping, message filtering, colors, scale restoration, scroll and timer order.
The draw calls, player lookup, clearing and timer mutations are intercepted.
These checks do not exercise the graphics backend or the running game.
