# Statistics, outro menus and save-slot timestamps

These AI-assisted reconstructions use the GR8E69 executable, its original
file records and the localized strings referenced by each method. All three
units use the existing ProDG 3.8.1 frontend compiler profile. The original
private hash caches, their initialization guards and the formatter's output
array are resolved by name in their respective files.

## Statistics screen

The event handler at `0x801956a0` and `UpdatePlayerStats` at `0x80195934`
belong to `handlerStatsScreen.cpp`. The latter receives four Boolean
arguments. Its first two choose cumulative totals and the completion
screen's medal and star logic. This body does not read the final two.
Calls returning the 52-byte `SLevelStatsSummary` fill a temporary before
the display copy. The seven location values map to head, torso, groin,
left leg, left arm, right leg and right arm in that order.

Bonus count 11 selects the Invalid script. Accuracy uses unsigned integer
division with a zero-shot fallback and a cap of 100. The Pearl variant
hides shooting statistics and relabels enemies as enemy planes. SKU 3
also clears the hit-location labels. The completion display checks mask
`0x08000000` of the profile word at `+0x32074` before rating performance.

## Outro menus

The two event handlers at `0x80197844` and `0x80197e28` share strings in
`handlerPauseOutro.cpp`, including the button scripts and the save package.
The co-op method forwards unhandled events directly to the first method
with the original object pointer. This supports modeling
`HandlerPauseOutroCoop` as a subclass of `HandlerPauseOutro`. Their full
original class declarations remain unknown. The existing shell factory
continues to match with this declaration.

The words at `g_Shell + 0x3bf8` and `+0x3bfc` select one of four localized
continue labels. In mission 5 either word suppresses the historical movie.
Their exact meaning remains uncertain, so the source keeps their existing
field names. The two save messages select player 0 or 1 before beginning
the save flow.

## Save slots

`handlerSaveSlotBase.cpp` contains `EmitNumber` at `0x801993d4` and
`ToString` at `0x801994b0`. User message 1118 supplies the format. The
lowercase `%m` displays minutes and uppercase `%M` selects a localized
month name. Months outside 1 through 12 use message 1115. The clock modes
`%k` and `%h` add one to the hour before display. The `%K` mode maps
midnight to 12. The original expects a valid localized template and output
short enough for its fixed buffers.

[Isolated PowerPC checks](../../tests/test_frontend_save_handlers.py)
exercise the original and the linked sources with stubbed services. They
cover timestamp formatting, co-op labels and save selection, fallback to
the historical movie event, and the normal and Pearl statistics paths.
