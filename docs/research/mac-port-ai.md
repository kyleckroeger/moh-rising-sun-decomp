# Mac port research · AI and navigation

[Player reports and mission tests](mac-port-player-reports.md) · [Port proposals](mac-port.md) · [PowerPC tests](../../tests/test_mac_port_ai.py)

**Start with delayed hearing.** Trigger two distant sounds close together. At
the receiving script, compare the event argument with the soldier's own threat
and the point it actually investigates. The first two disagree in an isolated
test. The third determines whether changing the timer payload will help players.

These notes and tests were prepared with Codex assistance. They describe the
[GR8E69 US Disc 1 revision 0 source at 95629c4](https://github.com/lifewillbeokay/moh-rising-sun/tree/95629c4638f3e1be1970aa2bdf4a25e38acabbc1).
The matching target stays the reference. All changes below are proposals for
a future Mac implementation. Keep the PowerPC expectations fixed when adding
port tests. Neither the proposed changes nor any mission behavior has been
validated in a running game.

## Reproduce the observations

Follow the [build guide](../Build.md) to import the pinned original locally.
Use a Python environment with Unicorn 2.1.4. From the repository root run

```sh
python3 -m unittest discover -s tests -p 'test_mac_port_ai.py' -v
```

- `TestOriginalAI` runs 18 cases against the size- and SHA-256-checked executable.
  The tests skip without Unicorn or the local executable. A different executable
  fails verification.
- `TestRebuiltAI` repeats the same assertions with **one unit per test** overlaid
  on the original. Each test names its unit in `self.fixture(...)`. Run
  `python3 tools/reconstruct.py` to supply fresh outputs before comparing.
  Missing units skip individually. A present file alone gives no assurance of
  freshness or a byte match.
- For this investigation, all 16 distinct units named in the tests were built
  individually and passed the project's `verify_unit` byte comparisons. Both
  sets of 18 tests passed. This is isolated PowerPC execution with synthetic
  objects and selected stubs. The original-object baseline, complete source
  build, game boot and live missions were outside this check.

The eleven observations below each have a baseline assertion, an open question
and a proposed port test. Seven further cases isolate competing explanations.
The names are searchable in [the test file](../../tests/test_mac_port_ai.py).
Field references point into the [mission test plan](mac-port-player-reports.md).

## Running the campaign tests

The [campaign suite](../../tests/test_mac_port_campaign.py) uses the same
verified GR8E69 revision 0 executable for both discs. These cases run the
original PowerPC routines without source overlays. Use Python with assertions
enabled and Unicorn 2.1.4. From the repository root, substitute local image
paths and follow the [build guide](../Build.md#check-the-input) for the
one-time Disc 1 import.

```sh
export MOHRS_DISC1="/path/to/Disc 1.nkit.iso"
export MOHRS_DISC2="/path/to/Disc 2.ciso"
python3 tools/import_disc.py "$MOHRS_DISC1"
python3 -m unittest discover -s tests -p 'test_mac_port_campaign.py' -v
```

After import, set either image variable or both. Each missing variable skips
its disc group. Both groups skip without Unicorn. Four synthetic reader tests
need only Python. The [test reader](../../tests/mac_port/disc.py) handles
the uncompressed NKit ISO and sparse 2 MiB GameCube CISO used here. It checks
the game ID, disc number, revision and complete ELF against the pinned
original. This leaves the Disc 1 build importer unchanged.

To record the measurements, prefix the test command with
`MOHRS_WRITE_TRACES=1`. It writes CSVs to ignored
`scratch/mac-port/disc1/` and `scratch/mac-port/disc2/`, replacing files of
the same name for the selected discs. A two-disc run produced 287 rows.

| Test | Local trace | Rows | What to compare |
| --- | --- | ---: | --- |
| `test_navigation_layouts` | `layouts.csv` | 9 | Cells, connected components and paired links |
| `test_buddy_bumps` | `bump.csv` | 12 | Event counts, deadline and move-away flag |
| `test_door_height` | `doors.csv` | 144 | Requested height, network and A* startup |
| `test_pistol_pete_routes` | `routes.csv` | 18 | Direct and staged orders in two trigger orders |
| `test_stall_recovery` | `stalls.csv` | 32 | Progress, elapsed time and position changes |
| `test_buddy_zone_backtracking` | `buddy_zones.csv` | 12 | Active zones and the ID returned to the caller |
| `test_tank_trigger_membership` | `tank.csv` | 3 | Create and retirement trigger membership |
| `test_hit_credit_and_medals` | `hits.csv` | 57 | Group counts, accuracy, stars, medal and cumulative totals |

The cave, zone and tank cases use Disc 1 only. See the [pathing results](mac-port-pathing.md)
and [scoring results](mac-port-hit-credit.md) for the supplied inputs, intercepted
services and proposed Enhanced tests. Live replays remain open.

## Hearing and alert state

### Delayed events share the last sound · `test_hearing_context`

**Observed.** A at X=0 and B at X=30 each have range 6. Sounds at 2 and 32
reach one listener each. Their stored threat positions are 2 and 32.
Both delayed event 49 calls carry 32. Reversing the input order makes both
carry 2. [Sound propagation](../../src/ai/AIThreatsSound.cpp#L52-L55) writes
a static threat, then [timer registration](../../src/script/timer_register.cpp)
retains its address. The test exercises the timer through dispatch and stops
at the script event boundary.

**Port test.** In [Singapore Sling](mac-port-player-reports.md#singapore-sling),
check which value the script reads. If the argument matters, give each accepted
timer its own snapshot with a validated source handle. Preserve the earlier
timer when duplicates compete. In either order require A=2 and B=32 at
dispatch. Cancel one event, destroy its source and reload a checkpoint in
separate trials. No stale reference, second delivery or leaked payload should
survive [removal](../../src/script/timer_remove.cpp).

### An unwritten word can skip a listener · `test_noise`

**Observed.** [MakeNoise](../../src/ai/AIThreatsMakeNoise.cpp) compares an AI
pointer against a stack slot it did not write. For type 2, seeding that word
with zero, A's address, B's address or 1234 delivers to AB, B, A or AB,
respectively. The probe deliberately controls the old word. How often a real
call frame contains a live listener address is unknown.

**Port test.** Capture inputs, caller and omitted listener in play. Initialize
the native exclusion explicitly. Start with no exclusion and check self-noise,
friendly and hostile sources before deciding whether a caller needs to exclude
itself. Do not assume the separate source argument is the intended exclusion.
Repeat under different optimization levels and allocator histories. Identical
inputs must yield the same recipient list. Record any Classic compromise.

### Threat lifetime depends on update count · `test_threat_decay`

**Observed.** For one simulated second starting at 1.0, 30 calls leave 0.70,
60 leave 0.40, and 120 clear the slot. [Update](../../src/ai/AIThreatsList.cpp#L36-L43)
subtracts 0.01 per call regardless of its time argument. These are artificial
AI frequencies. The original scheduling rate remains to be measured.

**Port test.** Count per-actor updates over original simulation time, including
slow frames. Reproduce that schedule independently of display refresh. Play
identical input at 30, 60 and 120 Hz display rates, then insert a hitch and a
pause. Require matching simulation ticks for expiry, investigation and
reacquisition. A smoother renderer must leave the combat timeline intact.

### Distance increases initial score · `test_threat_rank`

**Observed.** Simultaneous directed threats of type 3 at 2 and 80 units score
5.0004 and 5.64. [Scoring](../../src/ai/AIThreatsScore.cpp) adds a capped
squared-distance term and [ranking](../../src/ai/AIThreatsList.cpp#L87-L108)
selects the farther one. This concerns investigation priority. Weapon target
selection has its own [targeting logic](../Targeting.md).

**Port test.** Distract a guard with simultaneous nearby and distant sounds.
Log both the chosen investigation and the firing target. If guards abandon
credible nearby danger, try a bounded proximity bonus for equal kinds only.
Swap source order, vary kind and direction, and cross the 100-unit cap.
Keep explicit orders and higher-priority threats effective.

## Hit credit and simulation timing

### Equal time, different hit counts · `test_hit_counter_expiry`

**Observed.** Fire two identical projectiles (raw ID 21, script type 1)
at a soldier on team 2. Advance 20 simulation ticks between hits. The two
mixed sequences below contain the same update lengths in different orders.
Both produce two event 40 calls. The number of calls to `Set_hits(1, false)`
differs.

| Delta passed to each soldier update | Timer and count before second hit | Hit counts sent with event 40 | Credit calls |
| --- | --- | --- | --- |
| 2, 2, 2, 2, 3, 2, 2, 3, 2 | 0 and 1 | 1, 2 | 1 |
| 2, 2, 2, 2, 2, 2, 3, 3, 2 | 0 and 0 | 1, 1 | 2 |
| Ten updates of 2 or twenty of 1 | 0 and 0 | 1, 1 | 2 |

[Soldier hit handling](../../src/scene/SoldierBulletHit.cpp#L75-L84)
starts a 0.25 timer and increments a grouped hit count. The
[update](../../src/scene/SoldierBeginUpdate.cpp#L75-L80) clears the count
when it encounters a negative timer. Landing exactly on zero leaves the
count intact. A later shot can then increment it to 2, failing the
[credit check](../../src/scene/SoldierBulletHit.cpp#L135-L140).
The test overlays only the hit handler. The update runs from the original
executable. The update's source remains a [partial reconstruction](../../config/GR8E69/comparisons/scene_SoldierBeginUpdate.json).
Both the event receiver and statistics writer are observation stubs. The
test reaches neither actual health changes nor final medal scoring.

**Campaign follow-up.** The [scoring tests](mac-port-hit-credit.md) identify
raw ID 21 as the NPC shotgun and 22 as the player shotgun. They follow
credit through the results screen and in-memory medal award. Resetting
both fields at expiry still allows an ally to consume credit during the
active window. Test [shooter and shot identity](mac-port-hit-credit.md#proposed-mac-port-fix)
alongside the expiry cases.

**Port test.** In [the hit replay](mac-port-player-reports.md#hit-feedback-and-accuracy),
capture real deltas, weapon type, shot grouping and final statistics. For an
optional correction, clear both fields when the timer reaches or crosses
zero. Verify the four schedules agree for separated shots. Hits intentionally
grouped within one shot must still earn a single credit. Compare at the
expiry boundary and on either side before enabling the change.

## Targeting and mounted guns

### A translated gun changes the decision · `test_gunner`

**Observed.** The gun faces +Y. One hostile player stands one unit behind it.
There is no active target or rear-hit flag. At player Y=2 and 4.99 the gunner
chooses to leave. At 5 and 102 he stays. [ShouldILeaveMMG](../../src/ai/MMGLeave.cpp#L69-L86)
uses the length of the player's world position for the five-unit check even
though the direction is gun-relative.

**Port test.** Log which branch wins in [the gunner replay](mac-port-player-reports.md#mounted-guns).
Try measuring the offset before normalization. Translate and rotate the whole
setup, then vary actual separation through 4.99, 5 and 5.01, front and back.
Identical relative geometry should agree. Preserve the claim, active-target,
forced-post and explicit hit paths.

### One scripted object supplies another's visibility · `test_scripted_sight`

**Observed.** Distinct non-AI targets with null AI pointers
[compare equal](../../src/ai/target_identity.cpp#L3-L11).
With only the current object at X=2 visible, the [object sight check](../../src/ai/AIObjectLineOfSight.cpp#L115-L130)
tests 2 but returns the candidate at 32 and remembers 32. The visibility
callback is a stub. This case requires two different scripted objects in the
two slots. It does not establish that ordinary soldiers see through walls.

**Port test.** Log target kind, identity, tested point and returned point.
For scripted targets compare script identity exclusively. For AI targets
retain the AI comparison. Test identical, distinct, mixed and empty targets
with visibility reversed. Require a visible candidate to be the one actually
tested and remembered. Keep intentional target sharing explicit.

### A recent last-seen point can clear early · `test_memory_without_target`

**Observed.** Start each trial with no target and a valid remembered point.
[UpdateReactionTime](../../src/ai/targeting_reaction.cpp#L4-L11) clears it at
ages 0.1 and 2.99, retaining it at 3 and 10. A cleared point never reappears
in this test. [SetTarget](../../src/ai/AITargetSet.cpp#L14-L35) can itself
clear the flag, so first establish whether this input state occurs in play.

**Port test.** In [the hill ambush](mac-port-player-reports.md#hill-ambush),
trace the last sighting, target change, clear reason and next search goal.
If the state occurs and breaks pursuit, keep a search point until a measured
deadline. Test just before, at and after expiry. Reacquisition refreshes it,
explicit cancellation clears it and the guard gains no information about
subsequent hidden movement.

## Navigation and followers

The [campaign follow-up](mac-port-pathing.md) tests these mechanisms with
placed actors, triggers and navigation data. It follows pending relocation
through the soldier's position setter and checks buddy movement requests
against actual door cells. A live replay is still needed to establish
collision, script response and what the player sees.

### Indirect routes favor the farther exit · `test_network`

**Observed.** With two direct exits at XY distances 2 and 20,
[GetLinkGoingTo](../../src/pathfinding/PathNetwork.cpp#L54-L96) chooses 2.
For routes of equal depth through separate intermediate networks it chooses
20. Reversing list order preserves both results. The comparison changes
direction. The test measures the first exit only.

**Port test.** Capture actual network crossings, reachability, allowed links
and complete route lengths. Try selecting the lowest traversable total cost
with stable tie breaking. Include a short first leg with a long detour, a
blocked exit, a cycle and a disconnected goal. Preserve scripted waypoints.
Apply this only to actors that actually cross networks.

### Separate pauses accumulate toward a teleport · `test_stall`

**Observed.** Start ten units from the waypoint and sample distances
`10, 9, 9, 8, 8, 7, 7` one second apart. On an active route between nodes
[the progress check](../../src/ai/AreaPathUpdate.cpp#L144-L158) counts
`1, 1, 2, 2, 3, 3, 0` and requests a single-player teleport to (20, 0, 0).
Setting the multiplayer flag gives a final count of 4 with no request.
With the start and goal on one node the counter remains zero. The test ends
at [the request](../../src/ai/PathWalkNext.cpp#L5-L9).

**Port test.** In [Pistol Pete](mac-port-player-reports.md#pistol-pete),
reset the stall streak on meaningful progress toward the same waypoint.
Replan around a persistent obstruction before moving the actor. Require
no warp for this sequence, recovery for a fixed obstruction or oscillation,
and no skipped trigger. Trace the actual destination and visibility from
each player camera. Preserve separate multiplayer and same-node handling.

### Exiting an inner buddy area loses the outer identity · `test_buddy`

**Observed.** Enter A, enter B, exit B, exit A. Queries for (A, B) return
`10, 01, 01, 00`. [BuddyFollowBehavior](../../src/ai/BuddyFollowBehavior.cpp#L125-L137)
counts entries but keeps one ID. Immediately after exiting B it still reports B.

**Port test.** Check for distinct overlapping areas in authored maps before
changing anything. If found, track membership by ID and preserve the intended
priority of active areas. Test both exit orders, duplicate entries, respawn and
reload. Only A should remain after leaving B in this sequence. Do not infer
a connection to the two-human co-op tether from this AI helper.

## Controls for interpreting reports

| Test | Behavior in the isolated call | What to verify before changing a mission |
| --- | --- | --- |
| `test_rear_hit` | Calling [HitFromBehind](../../src/ai/MMGBehaviorFlags.cpp) at time 10 sets the flag, retry time 15 and event 268. A claimable gun then returns leave. | Trace whether damage actually delivers the notification. Compare [retry and forced assignment](../../src/ai/MMGBehaviorScore.cpp) before changing distance logic. |
| `test_buddy_contact` | On an enabled buddy, [bumps](../../src/ai/BuddyFollowBehavior.cpp#L147-L160) at 10 and 11 extend the deadline to 16 and 17 with one event 268. Finishing clears the move and signals again. Another bump signals again. | Record physical contact, requested side step and actual motion separately from a blocked shot at a distance. |
| `test_disguise_noise` | With both player data words at +0x10 and +0x14 set, [IsPlayerDisguised](../../src/script/is_player_disguised.cpp) returns false when armed. [MakeNoise](../../src/ai/AIThreatsMakeNoise.cpp#L26-L44) still suppresses type 48. Type 49 passes. Clearing either word lets both pass. | The weapon query and propagation sink are stubbed. Trace real [trigger noise types](../../src/script/make_noise_from_input_trigger.cpp). Only align the two policies if designers want drawing a weapon to expose this noise. Check all flag pairs and both weapon states. |
| `test_threat_events` | Type 48 [maps to threat kind 2](../../src/ai/AIThreatsSound.cpp). Given kind 2, [ReactToThreat](../../src/ai/AIThreatsReaction.cpp) sends 457 in state 2 and 456 in state 3. States 1 and 4 send neither and leave the reacted flag clear. | Trace numeric state, handler, timer and actual alarm separately. Keep the state distinction until the script's response is known. |

### Checkpoint and impact controls

- `test_checkpoint_triggers` uses three trigger slots. Both [Save and Load](../../src/bpd/property_setup.cpp#L298-L312)
  deliver event 422 to the first and third scripts in order, skipping the empty
  middle slot. The test stops before script handling. Compare the serialization
  mode and restored door state in the [hotel replay](mac-port-player-reports.md#hotel-exit).
- `test_static_hit_type` passes two projectiles to a [scripted static object](../../src/scene/StaticObjectBullet.cpp).
  With a stubbed contact and no firer, event 40 contains type 28 for raw
  projectile 14 and type 2 for raw projectile 28. The [mapper](../../src/bullets/ProjectileScriptType.cpp)
  runs inside both impact tests. Confirm which class actually receives the
  hit and what the extinguisher emits in the [ship replay](mac-port-player-reports.md#shipboard-fire).
- `test_soldier_hit_direction` sends the same pair to a [soldier](../../src/scene/SoldierBulletHit.cpp#L70-L132)
  in single-player. Raw 14 produces no hit event. For raw 28 at contact
  feature 3, damage 10 becomes 5. Aligning the shot with the soldier's
  forward vector yields direction 1, opposing it yields 0. No body-part name
  is assumed for feature 3. The [gunner replay](mac-port-player-reports.md#mounted-guns)
  must still establish how a mission script interprets the event.

See also the existing [mounted AI](../../tests/test_mounted_ai.py),
[area path](../../tests/test_area_path_walk.py) and [sight](../../tests/test_ai_sight.py)
checks for adjacent behavior.
