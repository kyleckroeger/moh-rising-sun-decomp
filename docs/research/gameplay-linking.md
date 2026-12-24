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
The [controller defaults](../../src/data/script.s) reproduce that table
at `0x802c26b0` using the 12-byte `CInputEvent` layout in `Shell.h`.
Only the flags and dead-zone bytes can start nonzero. The companion
`MOH3RDC.ELF` has a different flags byte in event 12 (zero-based),
`0x22` instead of the DVD target's `0x02`. The build preserves the DVD
defaults.

The stick helpers at `0x800d58d8` and `0x800d5988` read signed axes at offsets
2–3 and 4–5. The shared status view also exposes the triggers and the device error byte.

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

## Controller input and motor updates

AI-assisted reconstruction from GR8E69 using the existing ProDG 3.8.1
profiles. `CGcDevice::UpdateActuators` at `0x800d5ef4` matches 1,092
code bytes and a 72-byte constant pool at `0x802a1c38`. All exits
return zero. Frames are converted to seconds at 60 Hz. An error byte
at device-status offset 10 suppresses all motor handling.

The routine tracks the first actuator only. It treats brief gaps up
to half a second as part of a run. Crossing twenty seconds forces a
hard stop and the timer resets after a five-second cooldown. A pause
also stops a running motor. Effects 1 and 2 use opposing ramps. The
original truncates the peak and scaled amount separately in the first
ramp. Strengths below 25 or above 230 become zero or 255 respectively.
The duty cycle divides a tenth of a second between on and off phases.

| Guarded comparison | Target bytes | Native bytes | Differing bytes | Objdiff |
| --- | ---: | ---: | ---: | ---: |
| `CInputManager::Update`, later [exact](game-partials.md#second-batch) | 1,448 | 1,428 | 918 | 96.95304% |

The device update at `0x800d5a38` applies the square stick clamps at 44
and 34, scales the two pairs of axes and expands individual buttons to
full bytes. A neutral trigger difference selects the horizontal substick.
It matches all 656 bytes. Controller checking at `0x800d7190`
compacts active ports, assigns minus one to the rest and updates the
shell count. It matches with a byte return declaration for `GetNumDevices`.
Four other verified callers narrow that value again; they call an inline
accessor, `GetDeviceCount`, whose name is inferred.

The manager update at `0x800d68fc` clears event values before applying
the active key map. Its first halfword selects the event and the second
selects a button mask or a device byte. Event flags select analog input
(1), rising edges (2), centering (4), response curves (8) and requiring
the full button mask (16). The next byte supplies the dead zone.
The profile's analog sensitivity and turn speed control the signed
curve. The first nonzero event records the port at `+0x2400`.
The original assumes valid maps and event tables. Loop direction,
table addressing, branch layout and temporary storage still differ.

The observed 0.01 sensitivity floor at `0x802a1cfc` precedes a pool
aligned for the integer conversion constant. A separate read-only
subsection holds that float. Both pool extents and the local cubic-mode
word at `0x802c3434` pass native comparison.

[`test_device_input.py`](../../tests/test_device_input.py) runs original
and compiled PowerPC routines with stubbed pad hardware and shell
services. It checks inactive ports, axes and buttons, motor ramps and
timeouts, controller reassignment, edge detection, response curves and
clearing disconnected input.
