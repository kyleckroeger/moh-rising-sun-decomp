# Menu handler destructors

The GR8E69 symbol table contains a group of short virtual destructors. Most pass
the object pointer and destruction mode to the `PackageHandler` destructor. The corresponding virtual tables distinguish the handlers even
when the code has the same shape.

The AI-assisted reconstruction keeps [PackageHandlers.h](../../include/game/PackageHandlers.h)
as the public include. It includes one header per handler class. No handler declares
its destructor, so the compiler writes the implicit one and the class table as weak
sections of the file that defines the class's first virtual function. Each
`handler*.cpp` in [src/frontend](../../src/frontend) emits exactly the destructors and
tables of its own classes, and the original linker gathered them in the order of those
files.

The emitted tables provide independent checks on the declarations.

- `HandlerMPJoin` inherits the initializer at `0x8018a0a0` from
  `HandlerQuadrantGroup`.
- `HandlerMPBots` and `HandlerMPBotChild` override initialization at
  `0x8018cfc4` and `0x8018e4d4`. Their [menu code](frontend-mp-bots.md)
  is a separate comparison.
- `HandlerNameEntry` retains the keyboard sound handler and two additional
  string slots. Its table occupies 72 bytes.
- `HandlerProfileSelect` has another base. Its [separately verified destructor](base-destructors.md)
  restores the scan task table before delegating to PackageHandler.

The additional eleven tables include the shell's audio and online menus,
two pause outros and the co-op split screen. The call at `0x8028e0f8`
selects the `HandlerSplitScreen` destructor. The same base supplies the
event slot at `0x801899f8`, while the co-op class overrides `Init` and
`GotoNextScreen`. Both use a 96-byte view. The audio constructor stays
inline in the shell factory, where its work and constants already match.

Each of the 38 functions contributes 32 bytes of verified code. All 1,216
bytes and the full corresponding virtual tables must match. The tables
contribute no code bytes. [The isolated dispatch test](../../tests/test_menu_destructors.py)
checks the table entry and object adjustment and exercises modes 0, 2 and
3 with a stub for the base destructor. It does not instantiate a live menu.
