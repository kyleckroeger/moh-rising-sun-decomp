# Bot decisions and input in GR8E69

These AI-assisted reconstructions use the pinned executable, the existing
ProDG profile and the scoped declarations in `AIBot.h` and `Shell.h`.

## Bot selection

At `0x8009c1e8`, `CBotObject::GetValue` shares its original read-only pool with
`UpdateEnemyInfo`. Building both beside `BotEvent` reproduces the complete
1,896-byte span, 112 read-only bytes and 20 writable bytes. The callback was
already linked. The posture query previously matched only in comparison mode.

Reading the enemy's crouch state before the visibility call lets the compiler
reuse the position temporary at stack offset `0x18`. An explicit selected
pointer outside the loop reproduces the stores to the bot's current enemy
pointer and to the selected entry's AI pointer. Damage decays even for
entries skipped as self or absent. Status 11 clears damage. An unseen enemy
with a previous sighting can still win through the damage adjustment.

## Controller state

The 2,284-byte device record has two 32-byte actuator slots starting at
`+0x20`. The setter at `0x800d5d54` redirects effects 3 through 8 to effect 10,
sets intensity 177 and selects slot zero. Effect 13 accepts channel zero and
truncates the scaled magnitude through an unsigned integer. The slot names
describe the observed reads and writes.

`CGcDevice::Reset` clears 28 bytes beginning at `+2`, copies 181 event records
from the 2,172-byte `masterEventTable` symbol and clears the final 16 bytes.
The stick helpers at `0x800d58d8` and `0x800d5988` read signed axes at offsets
2–3 and 4–5. The local status view covers only those fields and the button word.

`CDeviceManager::Update` at `0x800d63c8` snapshots four port states, resets
newly active pads and compares the active count and changed entries. The
original has an extended-port branch gated by `field23b8` even though the
state table symbol spans four words. The signed `IsActive` also tests only the
upper bound. The checks here use valid ports. The frame guard at `0x802c26ac`
suppresses duplicate PAD updates. The call to `CScreen::GetVSyncs` passes no
screen instance, and the callee touches only the static frame count.

`tests/test_gameplay_linking.py` compares isolated PowerPC executions with
stubbed services for visible and unseen targets, damage, stick limits, event
table replacement and actuator selection. These checks do not run the game.
