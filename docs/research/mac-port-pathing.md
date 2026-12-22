# Mac port research · Campaign pathing

[Campaign tests](../../tests/test_mac_port_campaign.py) · [Pathing cases](../../tests/mac_port/pathing.py) · [How to run](mac-port-ai.md#running-the-campaign-tests) · [Hit credit](mac-port-hit-credit.md)

**Start with buddy movement near doors.** The original game can choose a point near
world Z = 0 for an actor on an upper deck. Correcting only the requested height let all
41 previously rejected Supercarrier test cases start a path. A second problem affects
cave entrances in Pistol Pete. The pathfinder can select an entrance that the actor
cannot reach, even when a different entrance works.

Keep these tests as the Classic reference. For Enhanced, test each proposed change
separately against the same inputs and the [mission
replays](mac-port-player-reports.md). Codex assisted with the investigation and tests.

## Scope and confidence

The [read-only disc reader](../../tests/mac_port/disc.py) compares `MOH3RDVD.ELF` from
each US GR8E69 revision 0 disc with the repository's verified original. All three copies
were byte-identical. The tests cover nine campaign layouts and 8,463 navigation cells.
Only selected routes and positions were exercised. The [GameCube
guide](https://gamefaqs.gamespot.com/gamecube/589737-medal-of-honor-rising-sun/faqs/32033)
provides the player-facing mission names.

These are controlled calls to the original game routines in Unicorn. They establish what
the code does with these inputs. The player reports identify symptoms worth testing. No
report has been matched to a recorded playthrough. These tests do not run a complete
level, render movement, reproduce the player's controller inputs or simulate all
collision, mission scripts, loading boundaries and AI decisions.

The probe runs original BPD endian conversion, area import, point-in-trigger tests,
network registration, path selection, A* search and walk updates. It supplies trigger
properties decoded from the level objects, assumes registered volumes and links are
active, and supplies actors, clock and positions. It intercepts allocation, debugging,
square root, scene membership, script object lookup, event delivery and cancellation of
an unrelated walk type where needed. It does not overlay rebuilt functions. No matching
code or disc data was changed.

## Buddy movement at doors

[Players report blocked doorways and a buddy crossing a sniper's
aim](https://www.reddit.com/r/MedalofHonor/comments/lifbcq/). The contact response is a
credible lead for the door. The scoped-shot case still needs a separate sightline and
formation test.

The [buddy bump handler](../../src/ai/BuddyFollowBehavior.cpp#L147-L160) sent one event
268 for 30 contacts spaced a second apart with no completion in between. Each contact
extended the six-second deadline. When the test explicitly started the behavior, event
269 carried the move-away flag. The six layouts with `BuddyFollow` have a corresponding
handler at word 194 calling the helper at word 9. The helper requests 6.0 units with
option zero through built-in 110.

The test invokes [the movement
request](../../src/script/ai_set_run_away_movepoint.cpp#L9-L21) and then independently
calls the A* start routine using the point it wrote. The [vertex
search](../../src/ai/AreaPathGeometryB.cpp#L35-L52) sets candidate Z to zero and uses
**3D distance**. At high or low elevations the vertical difference alone can satisfy the
[six-unit threshold](../../src/ai/AreaPathGreedy.cpp). A small adjustment toward the
cell center leaves Z close to zero. That can also change which network the destination
belongs to.

### Supercarrier Sabotage, near MJ3_DoorMech_LD06

Both actors start inside flat cell 143 on network 1. The source is 0.6 units west of the
buddy. The same test was repeated in disposable memory with the geometry, partition
planes, triggers and actors translated vertically together.

| Input | Actor Z | Requested Z | Horizontal gap from player | Destination network | Path starts |
|---|---:|---:|---:|---:|---|
| Original | 10.5951 | 0.0098 | 2.5452 | 0 | No |
| Same XY, substitute only local floor Z | 10.5951 | 10.5951 | 2.5452 | 1 | Yes |
| Entire scene translated to zero height | 0 | 0 | 6.5080 | 1 | Yes |

The door tests cover 72 directions at 11 door records and 72 translated controls. Each
sample uses the center of the cell selected at a door, within four world units of its
origin, with vertical spread at most 0.05. Eight source directions were tried at 45°
intervals. Both positions had to remain in that cell. These tests use the source
position alone and do not assume the door was open or that a companion visited it.

* In Supercarrier, 49 requests across seven doors all proposed points. A* failed
  to start in **41 cases across six doors**. All 41 started with just the height substitution. The
  eight remaining samples already started. Repeating directions at one door creates
  related observations, so the fraction cannot estimate incidence.
* Across both discs, 69 of 72 samples proposed a point. Fifty had a horizontal gap below
  5.99 units. One failure in Singapore persisted after the height change. The translated
  controls sometimes returned no point at all. A successful start does not guarantee
  clearance.
* In Pistol Pete near `Door04` at 180°, the original request from cell 1974 proposed a
  point 1.51 units away horizontally on another network. The vertically translated
  control yielded 8.16 units on the same network. Both started paths.

The counts through the Z correction use the original scene. A failed start requires a returned
point. The Z correction changes only the returned height in memory. The final column
counts successful starts across **all** directions after translating the entire scene,
which may change the point or leave the actor without one.

| Mission and door | Cell | Directions | No point | Failed starts | Recovered by changing Z | Starts after translation |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `1_4` · `Door01` | 1493 | 2 | 0 | 0 | 0 | 0 |
| `1_4` · `Door04` | 1974 | 5 | 0 | 0 | 0 | 3 |
| `1_5` · `SB_Door_Hotel_01` | 515 | 8 | 3 | 1 | 0 | 4 |
| `1_8` · `Door01_PassengerCar02` | 390 | 8 | 0 | 0 | 0 | 7 |
| `1_9` · `MJ3_DoorMech_LD03` | 88 | 6 | 0 | 6 | 6 | 5 |
| `1_9` · `MJ3_DoorMech_LD06` | 143 | 8 | 0 | 8 | 8 | 8 |
| `1_9` · `MJ3_DoorMech_LD07` | 155 | 8 | 0 | 8 | 8 | 5 |
| `1_9` · `MJ3_DoorMech_LD08` | 190 | 3 | 0 | 3 | 3 | 1 |
| `1_9` · `MJ3_DoorMech_LD10` | 156 | 8 | 0 | 8 | 8 | 4 |
| `1_9` · `JPAQ_GoldRoomDoor_Door40` | 77 | 8 | 0 | 8 | 8 | 8 |
| `1_9` · `MJ3_DoorMech_LD04` | 105 | 8 | 0 | 0 | 0 | 8 |

**Mac port test.** Evaluate retreat distance horizontally and retain the height of the
candidate's walkable surface. Check reachability, body clearance and obstruction of the
player's intended path. Retry alternatives if the route fails. Avoid copying the actor's
height blindly on stairs or ramps. Keep existing orders and intentional combat holds.
Require equivalent decisions after translating a whole scene vertically.

## Pistol Pete cave routes

The [GameCube
review](https://www.nintendoworldreport.com/review/4202/medal-of-honor-rising-sun-gamecube)
describes both sides getting caught on trees or running against walls. Two independent
mechanisms deserve a replay. The cave tests isolate route selection. The tree-area tests
below isolate recovery after motion stops.

Pistol Pete has four network IDs and ten connected pieces before crossing triggers. A
shared ID does not ensure a walkable path. [Destination
selection](../../src/ai/AreaPathDestination.cpp#L16-L38) checks network IDs. [Link
selection](../../src/pathfinding/PathNetwork.cpp#L54-L96) favors nearer direct entrances
and farther indirect ones. Both comparisons omit the cost and reachability of the complete walk.

The following positions come from placed NPC and link records. The numbers 05 through 14
identify `AStarLinkPoint` objects. The probe paired them for testing. There is no claim
that a mission script issues those exact orders. At each update the driver moves up to
0.15 units toward the game's chosen waypoint. It bypasses world collision. For staged
runs the second leg starts at the actual simulated end of the first leg.

| Start → destination cells | Single request | Control reaching the same destination |
|---|---|---|
| 1408 → 3 | Chooses entrance 08 in disconnected cell 1428 and fails at startup | Go via 05 in reachable cell 1417, then cross 05 → 06 |
| 3 → 1974 | Picks 07 → 08, then reports cannot reach target on retry | Go via 1417, using 06 → 05 and then 13 → 14 |
| 1759 → 1417 | Both on network 0, direct search fails | Route through cell 3 on network 2, then return to 0 |

Every staged leg sent arrival event 154. The failed retry sent event 194. Reversing
trigger registration order preserved all three results.

**Mac port test.** Identify connected pieces within each network. Search over reachable
entrance and exit pairs, including paths that leave and re-enter a network. Compare
complete walk cost and honor disabled links. Test one disconnected target and an
intentionally locked gate alongside these successes. Never bypass a scripted barrier.

## Stall recovery

The [progress check](../../src/ai/AreaPathUpdate.cpp#L144-L158) accumulates failed
checks across periods of progress. The same-cell branch returns before reaching it. The
experiment follows a pending request into the [soldier
update](../../src/scene/SoldierBeginUpdate.cpp#L56-L63), through the original virtual
position setter, and reads the changed transform before animation runs.

| Controlled motion | Pistol Pete, cell 594 toward the tree-area trigger | River Kwai, Bromley position 426 toward 334 |
|---|---|---|
| Held in place | Jumps 8.538 units at 4 s | Jumps 8.470 units at 4 s |
| Four one-second pauses separated by three 0.4-unit advances | Jumps 7.338 units at 7 s | Jumps 7.270 units at 7 s |
| Same 1.2 units spread evenly over seven seconds | No jump | No jump |
| Allowed to follow waypoints | Arrival | Arrival |

From the **same Bromley placement** toward `NavPointID15` within cell 426, a 60-second
hold produced zero stall counts and no relocation. Free movement reached the point. All
patterns repeated at 30 and 60 updates per second. The harness imposed the block. It did
not identify a particular tree collision, prove an unbounded hang or establish that a
jump was visible.

The second Pistol Pete destination, `NavPoint11` in cell 643, produced the same timing
and jumps of 8.319 and 7.119 units. Across cells, the once-per-second counter ran 1, 2,
3, 0 when fixed and 1, 1, 2, 2, 3, 3, 0 under intermittent movement. The last zero
coincides with relocation.

**Mac port test.** Track meaningful progress over a rolling interval for local and
cross-cell movement. Detect oscillation as well as immobility. Try steering around the
obstruction and replan before considering off-camera relocation. Verify the new path
cannot skip triggers or cutscenes.

## Overlapping buddy zones on Guadalcanal

The original point-in-trigger routine found two pairs of overlapping IDs at navigation
cell centers. The [buddy code](../../src/ai/BuddyFollowBehavior.cpp#L125-L137) counts
entries but stores only the last ID. The test feeds changes in geometric membership to
its enter and exit methods.

* On 326 → 222 → 326, the actual sets were 1, then 1 and 2, then 1. The last query still
  returned 2.
* The same issue occurred for zones 9 and 10 on 2640 → 2639 → 2640. Starting from the
  opposite side reversed the stale ID in both pairs.
* Pistol Pete had no distinct overlapping IDs **at the tested centers**. The center scan
  can miss small intersections. No actual warp or checkpoint failure was established.

**Mac port test.** Track membership by ID and resolve priority among active zones.
Include backtracking, duplicate triggers with one ID, despawn and checkpoint reload.

## Escort tank triggers

[One player remembers the escort
stopping](https://www.reddit.com/r/MedalofHonor/comments/lifbcq/) and [a PS2 player
describes a town doorway](https://www.reddit.com/r/gaming/comments/kl4xjz/). Fall of the
Philippines has distinct buddy and town-square tank objects. The placed create trigger
shares ID `0x10023` with the town-square tank. A nearby retirement trigger shares
`0x600b5` with the earlier tank. At adjacent cell centers 568 → 462 → 463 the point test
gives neither, create only, then both. These are spatial tests of a possible scripted
handoff. The exact reported gate, trigger firing order, tank mode and cause remain
unknown.

In the [escort replay](mac-port-player-reports.md#escort-tank), trace both tank
identities, player crossing and reversal, spawn and removal, gate flags and [spline
versus A* mode](../../src/ai/AITankUpdate.cpp#L26-L36) before proposing a fix. Compare
normal traversal, stopping in the first volume, reloading there and advancing with a
partner behind. Do not auto-open gates or teleport the tank.

## Live replay

For a live GR8E69 trace, capture the actor's current script and state, room, XYZ, player
position, collision and movement order. Watch `BumpPlayer` at `0x800e5698`, the
move-away request at `0x800fbc48`, `GetFurthestVertex` at `0x800e8070`, network choice
at `0x800ec48c`, walk setup at `0x800e988c` and retry at `0x800eac10`. On a stalled
walk, log `UpdateAStarPathWalk` at `0x800ea2e0`, path + `0xa0` and soldier update at
`0x800bd864`. The first priority is confirming whether a real follower near LD06
requests the wrong floor and how the script reacts to rejection.
