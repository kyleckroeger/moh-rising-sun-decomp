# Menu handler destructors

The GR8E69 symbol table contains a group of short virtual destructors. Each
passes its object pointer and destruction mode to the base `PackageHandler`
destructor. The corresponding virtual tables distinguish the handlers even
when the code has the same shape.

The AI-assisted reconstruction keeps [PackageHandlers.h](../../include/game/PackageHandlers.h)
as the public include. It includes one interface header per recovered handler.
Each [implementation file](../../src/frontend/handlers) names that interface
with ProDG's implementation pragma. This lets the compiler emit the implicit
destructor and its own table in separate linkonce sections. These file
boundaries serve the reconstruction. The original source boundaries remain
unknown.

The emitted tables provide independent checks on the declarations.

- `HandlerMPJoin` inherits the initializer at `0x8018a0a0` from
  `HandlerQuadrantGroup`.
- `HandlerMPBots` and `HandlerMPBotChild` override initialization at
  `0x8018cfc4` and `0x8018e4d4`. Their [menu code](frontend-mp-bots.md)
  is a separate comparison.
- `HandlerNameEntry` retains the keyboard sound handler and two additional
  string slots. Its table occupies 72 bytes.
- `HandlerProfileSelect` has another base and emits additional native
  sections. Its destructor remains outside this group.

Each of the 27 functions contributes 32 bytes of verified code. All 864
bytes and the full corresponding virtual tables must match. The tables
contribute no code bytes. [The isolated dispatch test](../../tests/test_menu_destructors.py)
checks the table entry and object adjustment and exercises modes 0, 2 and
3 with a stub for the base destructor. It does not instantiate a live menu.
