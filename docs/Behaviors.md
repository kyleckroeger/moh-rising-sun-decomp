# AI behaviors

The soldier's high-level behaviors derive from `CBehavior`. Every class name, method
name and table comes from the symbol table; member names are inferred from use. The
functions are fragments of the original `Behavior.cpp`, `SwordBehavior.cpp`,
`PistolBehavior.cpp`, `RifleBehavior.cpp`, `NullWeaponBehavior.cpp` and
`PolemineBehavior.cpp`, compiled with the standard game profile and verified byte for
byte, with their native tables and literal pools. There is no Frontline counterpart.
`BuddyFollowBehavior.cpp` and `ScriptedBehavior.cpp` follow, along with fragments of
`AIThreats.cpp`.

## Verified

- `CBehavior` holds the owning AI object at `+0`, a frame count at `+4` and the enable
  word at `+8`; its table pointer follows at `+0xc`. Its virtual slots are declared in table
  order in `AITargeting.h`. `Update` adds its frame argument and calls
  `UpdateHeuristicScore` when forced or when the count passes
  `GetHeuristicUpdateFrequency`.
- The weapon behaviors add slot 14, `SetWeaponScript`. All five update their heuristic
  every 60 frames and report whether the score changed. `GetType` returns 6 for the
  pistol, 7 for the rifle and the polemine, 8 for the sword and 9 for the null weapon.
- `StartBehavior` triggers event 269 on the weapon script and event 336 on the owner's
  script. `StopBehavior` triggers 271 when its argument is true and 270 otherwise.
- `ChooseSwordOrPistol` returns 1 for the sword when only the sword is usable, 0 when
  only the pistol is, and otherwise 1 when the target is within 10 units (squared
  distance below 100). It tests the embedded targeting module's address for null, as
  the original does.

- `CBuddyFollowBehavior` holds the original static defaults (`m_pBuddyFollowObject` and
  the four `m_default*` distances) and copies them at `Enable` unless `SetDistances` has
  already run. High-level state 4 selects the attack pair of distances. Its score is 90
  when the buddy is farther than its threshold or was bumped, and 0 otherwise.
- `CScriptedBehavior` scores 100 while a script is active and the current state's bit is
  set in the allowed-state mask (`0xffff` until `SetAllowedHighLevelState` first runs). A
  script started while one is running is held and swapped in by `StopBehavior`.
- `CAIThreatEvaluation` keeps fifteen 64-byte `ThreatInfo` slots from `+0x10`, a used
  count at `+0x3d0` and the most important slot at `+0x3d4`. `RankThreats` sorts all
  slots by score, numbers the used ones and records the last as most important. Score
  decays by 0.01 per `Update`; a slot below zero is cleared. Event 456 or 457 (from the
  threat type and state) tells the owner's script about a threat, and 458 that a
  threat's source died. See the [sound and scoring notes](research/mounted-ai.md#threats).

- `CBotObject` is the multiplayer bot. `AIBot.h` names only the members the landed
  functions touch; offsets are verified by those functions, but the class extent and its
  soldier base are not modeled. `GetClock` reads the clock inside `g_BotMan`.

- `CCoverpointBehavior`: the constructor, `StopBehavior`, `ReleaseResources` and the
  small setters match. It scores 70 while its cover point stays useful. The soldier's
  line-of-sight override, at `+0xdb8` and `+0xdc0` of the soldier AI object, follows the
  embedded coverpoint behavior and ends the 3536-byte allocation.

- `CMountedMachineGunBehavior`: the constructor, destructor (which withdraws any bid on
  its gun), `StopBehavior`, `ReleaseResources`, capabilities and the setters match.
  See [gun selection, scoring and transitions](research/mounted-ai.md) for the remaining behavior routines.
- `AI::Initialize`, `Restart` and `Shutdown`, `CAIActivityZone`'s point test and setters,
  and `CAILaggedVector::Init` and `Reset` match.

- `CBuddyLeadBehavior`: the constructor, heuristic, start and stop match; it scores 100
  while an unfinished checkpoint remains. `Checkpoint_t` is the original tag; only its
  prefix is observed. See [checkpoint caching](research/mounted-ai.md#buddy-checkpoints).
- `CGrenadeResponseBehavior` matches from registration through [response selection and
  cleanup](#grenade-responses), including the [distance and catch tests](Bullets.md#grenade-response-queries).
- `AreaPathNode.cpp`: the node array (`g_pPathFindingAreas`, sixteen bytes per node), the
  round-robin out-of-area update (fifty nodes per call) and the in-area byte at `+6`.
  `ImportAreaPathNodeNetwork` fixes up the BPD's `areas`, `points` and `bsp` arrays; its template
  instances name the record types `BPDPathFindingArea`, `BPDLinkEdge`, `BPDPathFindingBSP`
  and `BPDPathFindingBSPBranch`, and the vertices are `PropVec3`. A node lists
  `borderVertexCount + linkCount` vertex indices and `linkCount` four-byte link edges. A link's low
  14 bits are the neighbor's node index, and its two bytes index the owner's vertex list.
  A BSP walk ends on a non-positive branch value, whose complement is the node index. The
  geometry queries (containment, closest point, border and link edge intersection, centroid
  bias and line clipping) are matched. `CAreaPathNode`'s member names are inferred. The
  literal pool holds an unreferenced 0 and 1 after `ContainsPoint`'s (at `0x802a4194`), so
  the units around it leave those two words as original context.
- Bot state code: `SetCampingLookat`, `UpdateLookDir` and `WantToStrafe` and the bot's state handlers (`BS_Enter_Dead`, `BS_Dead`, `BS_Enter_Goto`,
  `BS_Enter_Combat`, `BS_Chase`, `BS_Enter_Camp`, `BS_Exit_Camp`), the move state, the threat
  and boredom queries, and a few team and weapon queries. Member names in `CBotObject` are
  inferred from these uses, and `CBotWeapon`'s table starts at `+0x1a20`. `eBotState` and
  `eBotMoveState` are original enum tags. The state names in `AIBot.h` are inferred from
  the handlers installed by `InitStates`. Movement values still use their numeric selectors. `OUT_OF_SIGHT_DELAY` is a function-local static as its suffixed symbol
  shows.
- `BotMan.cpp`: bot memory (`GetBotMem` hands out 11,568-byte slots), setup and cleanup. `MMG_Info`
  and `CampingPoint` strides come from `BS_Enter_UseMMG` and the camping point table.
- `BotArea.cpp`: the area and edge arrays and their accessors. `CBotArea` (sixteen bytes) and
  `CAreaEdge` (64 bytes) come from the symbol table with sizes from array strides; `jumpIndex`, `coverPoints`,
  `coverData`, `vertex0` and `vertex1` are inferred. `DwiAllocIdScope` is an inferred name for
  the save-and-restore of the allocator tag, reproducing the saved stack slot.
  `CAIAreaPathFinding`'s volume counters, finish flag and walk-type query, the path walk
  stop, trim and step functions, and the on-network test in `Update`. Its member names are
  inferred from these uses; `CAIPhysics` is at `+0x1c` and the solution list at `+0x88`.

The mounted machine gun's registries are three file-private maps: guns and feeders by link code, and one `MMGBidInfo`
(best bid and bidder) per trigger flagged as a gun point. `RegisterGun` and `RegisterFeeder` perform a lookup whose result
is unused before assigning; that is what the target does.

`WantToStrafe`, `ChaseDecision`, `DirectChase` and `CoverPointChase` share one unit because their literal pool holds a
double that must sit on an eight-byte boundary.

`WantToRetreat` builds a list of the empty weapon slots and then uses the random index as the slot directly; that is the target's behavior. Member names added for these functions are inferred from their use.

## Grenade responses

The six units for pool management, construction, scoring, startup, tracking and
assignment cover 12 functions and 6,008 bytes from file record 1079. The file's
compiler-generated static initialization remains original. Names for the fields,
list records and inline helpers are descriptive.

- `Initialize` reserves 20 active grenades (36-byte nodes) and 15 behavior
  pointers (12-byte nodes). `GrenadeAlive` skips a full pool. Removal assumes
  the behavior was registered, and assignment assumes the grenade is in the list.
- `UpdateGrenade` tests live soldiers on `g_pGermanList`, skipping the shooter.
  The first catch (event 165) supersedes any ground choice. On the navigation
  network the closest qualifying ground response wins, with squared XY distance
  below 9 for event 174 or below 36 for 175. Equal distances favor the first.
  The argument record carries the shooter's script object, the grenade and a
  count of other endangered soldiers passing the status and team tests.
- A supporting weapon allows a score of 95 for the assigned soldier or a
  run-away response (176) for another qualifying grenade within squared XY
  distance 144. Startup checks scene membership before sending any events.
  Finishing releases the assignment and clears bit 25 at bullet offset `0x25c`.
  Destruction removes the active record and clears matching script references.
  Caught grenades skip the cancellation events.

`tests/test_grenade_response.py` exercises the pools, selection, score, event
order and destruction on original and source-built PowerPC with stubbed callees.

## Area path search

The queue, node setup, search and path-walk fragments add 24 exact functions
and 6,412 bytes. The nine functions at `0x800e1760` through `0x800e1a43`
are adjacent list and heap methods without an established original file name.
The other fragments belong to `SearchNode.cpp` and `AIAreaPathFinding.cpp`.

The queue is a one-based minimum heap. Its first word holds the next free
index. A queued node uses its first word for the index and later reuses that
word for the linked-list pointer. The 16 KiB storage view follows the stack
frame and queue address in `GetSearchNode`. The node at +4 is the parent
during search and a free-list link after release. The accumulated cost at +32
and heuristic at +36 sum to the priority at +40.

Edge selection normally minimizes the sum of XY distances from the parent
position and the target to either endpoint. Multiplayer link type 2 uses the
midpoint instead. Jumps take an additional route through the bot area's
48-byte record, using the vector at +16 and destination index at +34.
When the search misses the goal it can still trim and optimize a path to
the visited node with the lowest heuristic. The return value still reports
failure. Direct-path traversal has a 10,000-step cutoff and a diagnostic.

The constructor installs the original dispatch table and passes the same
address to `RegisterWalkType`. Its destructor, walk type and stop slots
support the `IAILocomotionMethod` base view. The start and goal area pointers
are at +8 and +128. Link traversal uses a flag and two trigger pointers at
+164 through +172. The [network and volume notes](Paths.md#path-networks-and-volumes)
describe their selection.

`GetSearchNode` matches all 328 bytes. A cache hit consumes the first
solution node and returns the new head. Fresh searches can leave a fallback
head even when they return zero. `tests/test_area_path_search.py` checks both paths, heap
updates, edge selection, success and fallback, linked networks and destination
status codes on original and source-built PowerPC with stubbed callees.

## Area path walking

Nine functions in this part of `AIAreaPathFinding.cpp` match for 7,332 bytes.
The three adjacent setup routines at `0x800e9634` share the same failure
and walking diagnostics. The object and standard point paths reject
destination result 2 when the selector at +184 is zero. The bot path
accepts this result and raises both its start and the remembered position
by 0.4. The supplied-area overload bypasses projection when given an area.
A retry can fail before searching, or fail after projection and still set
the objective and retry deadline.

The greedy search at `0x800ebab8` compares squared scores and follows the
best area as it changes inside the link loop. The member at +16 holds the
jump record when the next area matches its destination index. The spline
pointer is at +24. The names for these fields and for the distance and
stall counters at +156 and +160 are inferred.

`UpdateAStarPathWalk` at `0x800ea2e0` now matches all 2,352 bytes. Accumulating
the waypoint dot product one component at a time reproduces the instruction
order. Movement can advance within 0.5 units in XY, or below 2 units when
that dot product is positive. A fourth stalled check triggers teleportation
in single-player.

`PathDistance` at `0x800ea264` matches all 124 bytes. It starts with the first
node as the previous endpoint and charges each subsequent node's cost against
its predecessor. Empty and single-node paths cost zero.

`GetNextNode` matches all 304 bytes and the four-byte intersection tolerance.
It checks the two-bit link type against 4, skips the previous node and reads
each endpoint's Y coordinate before X. Local references to the Y components
and separate boolean tests reproduce the original loop setup.

[`LineEndsAtLinkEdge`](../src/ai/AreaPathEdge.cpp) matches all 376 bytes at
`0x800e7d58` and the four-byte tolerance. It checks both vertices of the
link to the requested neighbor. Reusing a local squared distance for both
tests reproduces the floating-point registers for the second vertex.

`tests/test_area_path_walk.py` checks the original and source-built routines
with isolated PowerPC calls and stubbed dependencies. Cases include supplied
and projected targets, link traversal, crossing and stall thresholds, node
costs, failed retries and greedy search.

## Bot paths and cover

`CSplinePath` uses four control points, ten sample slots and two handles.
The adjacent routines starting at `0x800a19ac` place the sample index at
`+0x120` and the count at `+0x124`. The constructor at `0x80281610` initializes
the fourth words of the vectors. Its original source file remains unknown.
The cubic curve uses the two middle control points as endpoints. A duplicate
XY point or a blocked span can clear the sample count. The target advances
by at most one sample per call and falls back to the second endpoint.

`FindJumpConnections2` initializes jump points before checking its disabled
scan flag. When enabled, it examines unconnected area edges. On the first
addition for each area, `AddLink` moves the existing links into the shared
256-entry array. The two high bits of the first halfword encode link type.
The new link consumes a border vertex, so the total vertex count stays fixed.

`FindCover2` at `0x800a0e94` confirms a 112-byte `sCoverData` at bot offset
`+0x1b70`. The five position slots precede the area index at `+0x50`.
The copy includes the halfword at `+0x62` used to check teammate occupancy
and the edge pointer at `+0x64`. The final two words have unknown meanings.
On success, the edge endpoints fill slots 1 and 3 and the midpoint fills
slot 2. Extending each endpoint from the midpoint by a factor of 1.5 fills
slots 0 and 4. A failed search leaves the output untouched.

`CalcCheckEdges` sets per-endpoint flags using the two adjacent edges,
the cross product sign and a normalized XY dot test. `FindThreatPoints2`
seeds the first position from the tracked enemy without increasing the
count. `GetThreatPositions` can overwrite that slot, then append visible
endpoints up to a total of five. The two searches use the same
`CFloodSearch` declaration as the existing queue operations.

The soldier's cover behavior reads aggression and engagement range from
the script data. Aggression 0 tries selectors 5, 4 and 6 in order.
Aggression 2 tries 0, 1 and 6. Other values try 6 alone. The enum tag is
original and the numbered labels are descriptive. With no target, the
nearest usable point must pass team, zone, path network and obstruction
checks. The separate out-of-area pass has a budget of four iterations,
or two in multiplayer. Wrapping the list iterator consumes one iteration.

`IsPointVisible` matches all 144 bytes. It raises both endpoints by
1.4 and flips the low bit of the integer visibility result. The PowerPC
tests include results 2 and 3 to distinguish this from logical negation.

`FindMatchingXYEdge` matches 676 code bytes. It computes the XY distances
from both source endpoints to one candidate endpoint before moving to the
other. The tests check edge pairs in both orientations. The four-byte
tolerance and four-byte constant are verified separately.

[`SetJumpLinks`](../src/ai/BotJumpLinks.cpp) matches all 296 code bytes
and its four-byte constant. It copies both endpoints to temporary vectors
with `w = 1`, leaving the source records untouched. If a closest node
does not contain its point, the routine looks up the containing area
before saving the link indices. The copy helper is inferred.

[`WalkToCoverPoint`](../src/ai/CoverpointWalk.cpp) matches 1,164 code bytes
at `0x800f1f08` and a 52-byte constant pool. Passing the position and move
target by reference to the distance helper preserves the load order in
the approach and collision checks.

[`ChooseCoverPointByType`](../src/ai/CoverpointByType.cpp) matches 1,068
code bytes at `0x800f2bac` and 20 read-only bytes. It normalizes the approach
vector before testing the direction against 0.38 or −0.38. Selector zero
reverses the earlier distance comparison, so an ordinary finite candidate
that survived the first check fails this one. Cases five and four apply
opposite separation tests. The register and stack accesses support this
evaluation order. The original helper boundaries are unknown.

`CalculateOpenRatio`, `GetCapabilities`, `GetDirectionVector`, `GetPeekLocation` and
`CGraph::GetValue` also [match](research/game-partials.md).

`tests/test_bot_paths.py` compares the original and rebuilt PowerPC routines
with stubbed callees. It covers curve clipping, jump links, cover selection,
teammate and threat filtering, the copied record, and list traversal across
calls. All nine routines have isolated test cases, including edge pairing in
both directions, fallback area lookups, the three arrival events and all
seven selectors. These checks do not establish in-game behavior.

## Bot decisions and pickups

These AI-assisted fragments use the GR8E69 symbols and instruction streams
for `Graph.cpp`, `BotWeapon.cpp`, `BotState.cpp` and `Bot_Object.cpp`. The layouts in `AIBot.h` describe
observed accesses. Field names and helper boundaries remain inferred.

* The graph constructor clears the point count. `Set` installs a pointer and a
  count. Weapon setup uses eleven original tables of eight-byte pairs. Classes
  2 and 3 use shotgun curves for bullet indices 21 and 22, rifle curves
  otherwise. The pistol and bazooka both use the SMG ideal-range table.
  `RateWeapons` selects the first highest score among eligible slots.
* Ammo retreat saves the current weapon CRC at `+0x1c84`. `WantToRetreat`
  pairs the flag at `+0x1c88` with `FindWeapon` and the one at `+0x1c90` with
  `FindHealth`. The older labels were reversed. `AddHealth` clears the latter
  flag, even at maximum health. Its clamp converts the maximum through an integer.
* Retreat, chase entry, camping and mounted gun transitions reuse the original
  state messages and hand attachment name. The named read-only subsections
  keep these strings at their observed addresses. Recovery backs up while looking
  ahead and rotates the direction when the XY step falls short of three quarters
  of `BOT_RUNSPEED`. After more than 150 stuck frames, the default timeout sends
  event 40 with 100 damage. A running countdown resets the stuck counter.
* `ClearBotData` restores four weapon slots or delegates to `ResetWeaponSet`.
  The reset and tracking loops each visit eight 80-byte enemy records.
  `GetEnemyAI` supplies a `CAIObject` to the status and visibility queries.
  `HandleEvent` ignores self and team sounds before updating the sound position.
  `BelowAStarCheck` compares the bot's height against the lowest node vertex
  minus 1.5. Both the bot's `IsPointVisible` method and the two-vector
  free function flip the low result bit.

[`CBotObject::GetValue`, `BotEvent` and `UpdateEnemyInfo`](research/gameplay-linking.md)
link together with their complete literal pool. Asking for `PostureType` also
changes the capsule segment. `GetFollowTeammatePos` queries the target through
the scene node and returns a copy with its fourth component set to one.

`CBotWeapon::RateWeapon` at `0x800926e0` matches all 224 bytes and
28 bytes of constants. It checks the stored weapon but reads ammo and
refire rate from the argument. The ammunition graph result stays local
until the score has been computed. [PowerPC tests](../tests/test_bot_decisions.py)
stub the graphs, check both inputs and compare the returned score and
the two stored values. A missing weapon returns −1 without changing either
field.

[`IsObjectInBotFieldOfView`](../src/ai/BotFieldOfView.cpp) matches 1,156
bytes at `0x8009cb74`, plus 28 read-only bytes and 68 data bytes. After the
range and facing checks, the bot selects a standing or crouching sample.
A blocked line advances the index, wrapping from three to zero. If the
target was visible on the previous check, the bot can try four times, all
with the offset selected at entry. With the cycle disabled, it tries two
heights and leaves the index alone. The [vision tests](../tests/test_bot_vision.py)
compare both the sampled points and the changing index with the original.

[`UpdateTargetting`](../src/ai/BotAim.cpp) matches all 292 bytes at
`0x8009ec08` and 20 bytes of constants. Once the enemy is visible and the
timer is running, the branch at +0x68 jumps to +0x9c, past the timer
initialization checks. Reusing the elapsed time and next start locals
for the zero checks reproduces the floating-point register choices.
The local names and lifetimes are inferred. [PowerPC tests](../tests/test_bot_aim.py)
stub the clock and graph to compare target loss, visibility, timer resets,
the four-second boundary and the minimum skill factor.

The [three pickup searches](../src/ai/BotFindPickups.cpp) match together
under the standard ProDG 3.8.1 profile. `FindHealth` contributes 1,248
code bytes, `FindAmmo` 1,192 and `FindWeapon` 1,184. The 56-byte constant
pool and separate four-byte distance limit also match. The unit keeps the
`BotState.cpp` reference from the comparison. The global symbols do not
prove the original file boundary.

The scoring loop counts candidates and advances a byte offset by
`sizeof(PickupChoice)` each time. `CHOICE_AT` accesses one existing
32-byte array element at that offset. This lets the compiler use the
original stack base at +8, with alignment at +52 and score at +56.
The array itself still begins at +40. The earlier pointer loop produced
the same effective addresses but selected the array start as its base.
The offset loop reproduces all 3,624 code bytes without changing the
record layout. The original source spelling remains unknown.

The health and ammo searches cap candidate insertion at 50. The weapon search has the
same storage and lacks that check. The scoring pass assumes at least one
distance below ten million. These are observations about the original code,
not guarantees for arbitrary inputs. The vision loop selects one offset before
retrying a previously visible point, advancing the index on each obstruction.

Run `python3 tools/comparisons.py` to reproduce the differences.
`tests/test_bot_decisions.py` compares isolated PowerPC execution with stubbed
callees for recovery, health, weapon curves, pickup selection and posture.
Pickup cases include a tied score, selection of the last valid record and
a closer 51st item that health and ammo must ignore. The weapon fixture
stops at 50 candidates. These tests compare each linked function against
the original with external calls stubbed. They do not run the game.

## Empty mesh pass

[ShrinkAreaMesh](research/base-destructors.md#empty-callbacks) saves
the caller's stack pointer in a 224-byte frame and immediately restores
it. All 12 bytes match. The purpose of the reserved space is unknown.

## Inferred

- The names `aiObject`, `framesSinceUpdate`, `heuristicScore`, `weaponScript` and
  `swordDrawn`, and the description of the event arguments.
- `highLevelState` at `+0x10` of the pistol, rifle and null weapon: the constructor
  sets it to 4 and it is passed where the sword passes the AI object's high-level state.
- The `ECapability` enumerators are numbered only; what each capability means is not
  known. The enum's symbol-table tag is original.
- `CAIThreat`'s 16-byte alignment, from the gaps around it in `ThreatInfo` and from the
  slot address forms in six functions. The threat type values have no recovered names.
- The inline-virtual methods that the original emits at the end of each file (`GetType`,
  `GetScriptObject`) are written as ordinary out-of-line definitions in that order.

## Tactical scoring and targeting

`CAITactics` is an AI module that scores candidate positions: it rejects a point off the path network, too close to or
beyond the engagement range of the target, or outside the field of view, and otherwise sums an aggression term, an allies
term and an angle-from-target term. The term names come from the symbol table; the range and aggression fields of the
script data are inferred. [`FindTacticalPoint`](research/mounted-ai.md#tactical-position-search) compares eight offsets against the current score.

`CAITargeting`'s location targets are a global map of `_LocationTargetInfo` records, keyed by id or, for id -1, by the
script object's address. `GetLocationTarget` returns an uninitialized record with a null object when the id is absent; that
is the target's behavior. `SetTarget` keeps a count of targeters on each AI object and exposes it to scripts capped at 15.
`CAIModule` is the base these modules share; only its table pointer and [destructor](../src/ai/ModuleLifetime.cpp) are
known. The modules' own destructors are in [CombatDtors.cpp](../src/ai/CombatDtors.cpp) and
[MovementDtors.cpp](../src/ai/MovementDtors.cpp).

## Multiplayer bot setup

This AI-assisted reconstruction uses the GR8E69 `BotMan.cpp` symbols,
instructions and data. Eight verified functions add 3,796 linked bytes.

| Function | Address | Bytes |
| --- | --- | ---: |
| `DestroyBots` | `0x8009071c` | 152 |
| `FixDuplicateNames` | `0x800908cc` | 604 |
| `CreateBots` | `0x80090b28` | 292 |
| `CBotMan::Init` | `0x80091130` | 620 |
| `CBotMan::SetupMMG` | `0x8009140c` | 612 |
| `CBotMan::SetupCampingPoints` | `0x8009168c` | 704 |
| `CBotMan::InitBotAttributes` | `0x80092030` | 112 |
| `CBotMan::CalcTeamCentre` | `0x800920a0` | 700 |

`CreateBots` reads the requested count at settings offset `0x32022`.
It calls `GetBotMem` for its side effects before testing the shared
allocation. A nonzero word at +4 or the high bit of the first byte skips
a 20-byte slot in the table at `0x32140`. The target assumes enough slots
exist. It takes resource type 11 and returns the last `CreateBot` result.
The seven-pointer `g_pBots` array and the seven 13-byte name records in
`FixDuplicateNames` agree. Names are assumed to fit. The last occurrence
keeps the original name. Earlier duplicates get descending numeric suffixes,
truncating to nine characters before the suffix when necessary.
`DestroyBots` calls the virtual destructor in place, clears the slots and
resets the count. `BotClean` releases the block.

`SetupMMG` reads the original `MaxVerticleAngle` and `MaxHorizontalAngle`
keys, clamps each value to 0–45 degrees and stores radians. Its two axes
come from rotating the flattened right vector and its negative in opposite
directions. The stored point is 1.5 units behind the gun. The search uses
the gun node itself with a limit of 10 and stores the matching source trigger.
`SetupCampingPoints` collects both trigger classes before assigning targets.
ID 255 allows any group and requires a clear vision line with both endpoints
raised by one. The first eight accepted indices are kept. Range uses the
greatest horizontal distance among those eight. The [manager constructor](#bot-manager-and-ai-construction)
initializes 32 point records and 64 look targets. These loops do not check the
number of incoming triggers.

`InitBotAttributes` zeroes two groups of four floats per bot. The member
names reflect the stores, with their individual purposes still unresolved.
`CalcTeamCentre` averages positions on the requested team. Each eligible
bot can contribute a second point from `+0x1b60` if either horizontal
coordinate is nonzero, except in the state 2 and combat mode 4 combination.
A player contributes only with a non-null AI object. An empty team yields
the zero vector.

`CBotMan::Init` clears all eight bot and enemy slots, then the first and
third words of each 80-byte gun record. It enrolls bots and players as enemies
and assigns consecutive bot IDs. Static objects whose script class is
`Type11` go to `SetupMMG`. The collision setup makes two lookups for every
pair of seven player indices and leaves both diagonal entries unchanged.

`tests/test_scene_setup.py` checks empty and populated scenes, gun assignment,
collision pairs, creation, name suffixes, team averaging and camp selection
against the original PowerPC routines with stubbed external calls.

## Bot state dispatch and objectives

These AI-assisted reconstructions match the pinned GR8E69 instructions,
constants and mutable data with the ProDG 3.8.1 profile. The method names
and addresses come from the original symbols. Field names are inferred.

| Method on `CBotObject` | Address | Bytes |
| --- | --- | ---: |
| `StealthLook` | `0x80092868` | 448 |
| `InitStates` | `0x80092a5c` | 552 |
| `ChangeState` | `0x80092c84` | 504 |
| `ProcessState` | `0x80092e7c` | 780 |
| `BS_Goto` | `0x800932f0` | 1,052 |
| `SetNewObjectivePos` | `0x8009586c` | 1,320 |
| `CalcAStarPath` | `0x80095d94` | 548 |
| `UpdateCoverMovement` | `0x80097680` | 640 |
| `AssistTeammate` | `0x80098b98` | 564 |
| `FollowTeammate` | `0x80098e24` | 652 |
| `UpdateAI` | `0x8009a018` | 684 |
| `InitAI` | `0x8009ba04` | 420 |

`InitStates` stores eight member pointers at each of `+0x1610` (updates),
`+0x1650` (entry) and `+0x1690` (exit). Only mounted gun and camping states
use exit hooks. The compiler emits all 18 non-null pointer constants and
the initial reason string in the 152-byte pool at `0x8029d7a0`. The original
primary table at `0x802e40d0` begins with the `IDestructible` slots. Modeling
that prefix preserves virtual and direct member-pointer calls without
asserting the complete soldier inheritance layout.

`ChangeState` advances the bot's three-line history, invokes the old exit
hook before replacing the state at `+0x1b24`, calls the new entry hook and
records the time at `+0x1cd4`. `ProcessState` can override the normal update
for a forced target. It also replays saved paths using the two positions at
`+0x1f10` and `+0x1f20` and indices at `+0x1f30` and `+0x1f34`. A replay
leaves those saved inputs intact.

`SetNewObjectivePos` tries team assistance, supplies, following, camping,
mounted guns and finally a player start. `CalcAStarPath` stores the requested
point, then copies the pathfinder's projected destination back to the bot.
The two adjacent functions reproduce one 48-byte constant pool at
`0x8029daf0`, including the aligned integer-conversion constant. `BS_Goto`
switches to the camping or gun handler on arrival and suppresses ordinary
combat transitions during replay.

`AssistTeammate` searches for an ally with a recently seen enemy and selects
a cover position. `FollowTeammate` excludes nearby allies within three units
in the horizontal plane and avoids following other followers. Cover movement
selects between the two inner positions and checks edge endpoints. During
path travel `StealthLook` normalizes a horizontal movement vector and uses
the direction returned by `StealthLook2` to set a look target.

`InitAI` installs the soldier doodad and spline storage, selects the configured
or default weapons, initializes four weapon records, then sets up the states
and clears the event flags. `UpdateAI` runs the soldier update every frame.
When the low bits of the bot ID and logical frame number differ, it processes
enemy information with twice the frame interval, selects a weapon, checks
grenades, advances the state and handles firing. Movement, mounted gun timing
and event clearing run on both frame parities.

[`CBotObject::Init`](../src/ai/BotInit.cpp) matches 164 bytes at `0x8009b960`
and 16 bytes of constants. After initializing the soldier, it sets the
embedded volume's radius to 1.2 and its center to (0, 0, 0.9). It stores
only the three spatial components in the volume. The fourth word is
untouched. Returning the volume pointer from the inline radius setter
allows the vector assignment to finish before the owner and volume
pointers are written. The helper name and boundary are inferred.

`PathUpdate` at `0x8009d230` now verifies for all 1,192 bytes, its 232-byte constant pool, 24 writable
bytes and 32 bytes of recovery state. In the jump block the AI object owns
the pending counter and the pathfinding module provides the jump record.

[`CoverPointHasVisibility`](../src/ai/BotCoverVisibility.cpp) matches 376 bytes
at `0x8009e3ec` and eight bytes of constants. It rotates the horizontal
offset between cover positions 2 and 3 by a quarter turn and raises both
sight-line endpoints by one unit. A reference to the offset keeps the
original height during the rotation. The [probe tests](../tests/test_bot_cover_visibility.py)
compare the endpoints and return values for an inclined edge and a
zero-length edge.

[`test_bot_states.py`](../tests/test_bot_states.py) compares isolated original
and source-built PowerPC execution for every method listed above. It checks
table contents, callback order, history wrapping, movement, replay, objective
selection and team filtering with external calls stubbed. In-game multiplayer
has not been tested.

## Bot combat and AI collision tests

These AI-assisted reconstructions use GR8E69. The method boundaries and
field accesses come from the retail executable. Local helper names and
new field names in `AIBot.h` and `Bullet.h` are descriptive inferences.

| Exact method | Address | Bytes |
| --- | --- | ---: |
| `CBotObject::MoveToPeekPosition` | `0x800979c0` | 1,972 |
| `CBotObject::BotFireCurrentWeapon` | `0x8009a44c` | 1,508 |
| `CBotObject::BotFireWeapon` | `0x8009aa30` | 1,160 |
| `CBotObject::ThrowGrenade` | `0x8009afac` | 744 |
| `CBotObject::StrafeEnemy` | `0x8009b30c` | 888 |
| `CBotObject::HandleBulletCollision` | `0x8009bddc` | 836 |
| `CBotObject::GrenadeCheck` | `0x8009d6d8` | 940 |
| `CBotObject::AvoidGrenade` | `0x8009da84` | 1,492 |
| `CBotObject::AStarAvoid` | `0x8009e058` | 644 |
| `CBotObject::DirectPathOK` | `0x8009e2dc` | 216 |
| `CBotObject::OnCollision` | `0x8009e814` | 700 |
| `CBotObject::TeammateInLOF` | `0x8009ed2c` | 792 |
| `CSoldierObject::UpdateAI` | `0x800bdd9c` | 828 |
| `CAIObject::PerformCollisionTest` | `0x800da27c` | 1,332 |
| `CAIObject::IsNearbyPositionOnAStarMesh` | `0x800da7b0` | 908 |
| `CAIObject::IsObjectReachable` | `0x800dc29c` | 200 |

`MoveToPeekPosition` samples the cover line in quarter steps and raises
both visibility endpoints by one unit. Bots share the cached point and
one-second timer. The native unit includes the static vector and its
initialization guard at `0x803054f0` and `0x80305500`. The soldier update
translates the default emitter along its three axes and assigns the weak
target observer before calling the AI update. Firing through that emitter
honors the burst delay. The joint-based path constrains aim to the forward
direction with a 0.766 threshold and uses shoot type 3.

`GrenadeCheck` reads the first thrown bullet at factory offset `+0xc0`
and follows each bullet's `+0x1c` link. For moving grenades the timer
test subtracts the value at bullet offset `+0xb0` from a signed halfword
at properties offset `+0x64`. The adjacent timed flag stays at `+0x66`.
The scan and avoidance routines share one unit to preserve the native
double literal pool. Avoidance checks lateral paths and redirects the bot
along a border if its proposed step would leave the navigation mesh.

The two directional tests use eight offsets derived from forward and
right, scaling diagonals by 0.707. Collision style 3 probes at heights
1.2 and 0.4 before checking the ground. A miss passes the first call's
return value of -1 as the next distance. The downward probe uses -0.8
and a miss there returns zero.

`CBotObject::CalcMove` at `0x80099438` now matches all 1,688 bytes.
The yaw wrapper uses a local positive π bound. The speed test checks
both sides of the 0.1 threshold before deciding whether to send event
132. Preserving the separate comparisons also preserves the branch
taken for an unordered floating-point result.

`SearchNonAITargetsInFieldOfView` at `0x800db54c` now matches all 420 bytes.
`ComputeStatusThreatValue`, which reads status variables 2 and 6 and clamps
the result to 0 through 15, now matches. The target search
walks the registered map, falling back to a native object's position
when a script scene node is unavailable. Initialization order and virtual
call registers differ.

[`test_bot_combat.py`](../tests/test_bot_combat.py) exercises all 19
methods against both the original and native PowerPC code with stubbed
external calls. The checks include cooldowns, friendly fire, pickup and
bullet reactions, grenade selection, weak target changes, collision probe
arguments, threat bounds and a grounded jump. In-game behavior remains
untested.

## Bot edge and navigation tests

AI-assisted reconstruction from GR8E69. The following routines compile
byte for byte under the existing ProDG 3.8.1 profiles for their original
units, including the numeric pools and initialized data.

| Routine | Address | Code bytes |
| --- | --- | ---: |
| `CAreaEdge::GetEdgeVector` | `0x8009f540` | 148 |
| `CAreaEdge::GetMidPoint` | `0x8009f5d4` | 212 |
| `StealthLook2` | `0x8009f898` | 960 |
| `SetupAreaEdge` | `0x800a08e0` | 756 |

The two vertex indices at `+0x10` and `+0x12` address 12-byte points.
`SetupAreaEdge` records both incident edges, writes a unit XY normal
at `+0x20`, and tests parallel four-unit rays from the midpoint at heights
0.8, 1.4 and 2.0. The signed byte at zero counts consecutive blocked
rays. The word at `+0x0c` is assigned one. Its broader purpose is inferred.

`StealthLook2` checks points four units behind and ahead of the origin
against each eligible endpoint's shadow. The first endpoint reverses its
adjacent edge vector. The facing threshold controls early acceptance.
If no early return occurs, the routine still reports the last crossing.

| Comparison | Target bytes | Native bytes | Differing bytes | Objdiff |
| --- | ---: | ---: | ---: | ---: |
| `SetStrafeTarget` | 732 | 732 | 0 | 100% |
| `CalcCoverScore` | 828 | 828 | 0 | 100% |
| `InitJumpPoints` | 724 | 724 | 0 | 100% |

`SetStrafeTarget` now links with its contiguous `CanThrowGrenade` and
`StrafeEnemy` neighbors in one 1,740-byte unit. The signed random direction
uses an eight-aligned double at `0x8029df50`. The final zero-distance
literal at `0x8029df58` has its own four-byte section before the next
function's radius. The five writable values at `0x802c2490` also verify.
The isolated `Init` comparison still has 14 differing bytes. Its complete
16-byte constant pool starts at `0x8029df5c`. `InitAI` retains its existing
owner. The four attempts
try a side step, its mirror, straight motion and finally the opposite
longitudinal direction. The fourth attempt can issue a path even if invalid.

`CalcCoverScore` verifies with inline coordinate accessors taking the
current endpoint pointer for the debug call. `InitJumpPoints` first indexes JumpFrom
triggers in a 32-entry signed-byte table, then searches for matching
JumpTo IDs less than ten horizontal units away. The original assumes
the table fits. The [724-byte initializer](../src/ai/BotInitJumps.cpp)
matches at `0x800a0380`. It takes the jump-array base before the class
check, reuses the entry pointer for distance and link calls and selects
the landing height through a pointer to the z member. This last expression
is inferred from the load order in the failure diagnostic. The unit also
verifies 108 bytes of constants, four initialized data bytes and 36 bytes
of local BSS.

[`test_spline_and_cover.py`](../tests/test_spline_and_cover.py) compares
original and native PowerPC runs with stubbed visibility, paths and trigger
lookups. It covers the probe heights, missing neighbors, occupied cover,
jump distance cutoff and mirrored strafe attempt. These are isolated checks.

## Bot combat dispatch

The AI-assisted reconstruction of `CBotObject::BS_Combat` at `0x8009376c`
covers 2,648 bytes from the BotState.cpp file record. The first dispatch
can change combat mode before the second acts on it. A close enemy can force
a strafe, and an expired cover timer can trigger a chase. When a bot reaches
cover, a signed byte of one at cover +0x60 forces crouching and skips the
random check. Other values use the character skill at +0x38. The character
skill at +0x30 affects the final grenade decision.

The movement and combat handlers both use the two machine gun messages in
`BotStateMessages.h`. Named, aligned sections identify each complete string
in the movement handler's existing pool. The retreat and camp handlers own
the other two shared messages. The local damage distance, chase delay and
grenade chance symbols keep their original storage. They contribute no code
bytes.

`test_combat_dispatch` in [the bot combat tests](../tests/test_bot_combat.py)
compares thirteen isolated scenarios against the original. Checks include
cover selection, movement, waiting, peeking, the occupied gun path, and
state changes. Scene, clock, random, path and attack calls are stubbed.

### Bot burst timing

`CBotObject::ShootEnemy` gates on walking and friendly fire, requests a
reload for an empty clip with reserve ammunition and tracks the enemy
position. The burst timer at `+0x1e90` clears at equality. The fire call
still occurs on that frame. The two initial burst durations and the
literals around the aligned conversion pool are independently verified.
The deadline check is in `tests/test_respawn_and_drawing.py`.

## Mounted gun tracking

The AI-assisted [mounted gun handler](../src/ai/BotMountedGun.cpp) covers
2,492 bytes at `0x800947cc`. The bot moves horizontally to the gun and keeps
its height. It leads the visible enemy by four displacement steps, adds 0.8
to the height and records a separate aiming offset along its right axis.
The pitch calculation uses the full 3D distance. With a recent sound, the
handler aims horizontally. Otherwise the bot can hold its last target, look
toward a previously seen enemy or choose a random angle.

The firing cone clamps both angles before the bot updates its look target.
The gun transform uses the soldier's yaw and the clamped pitch. The grenade,
boredom and shot messages share their complete literals with the camp state.
The two other messages and the three tuning values belong to this unit.

Ten [isolated PowerPC cases](../tests/test_bot_combat.py) check firing and
friendly obstruction, tracking, waiting, the two out-of-cone paths and
transitions for nearby grenades, boredom, incoming shots and health. Matrix
builders, rotations, perception and state transitions use deterministic stubs.

### Bot creation

`CreateBot` at `0x80090c4c` reads the signed character selector from a
20-byte profile slot starting at `+0x32140`. The selector chooses the model
in resource type 12 and indexes the supplied character records. It also
appears at bot offset `+0x1a1c` while setting the name. The character record's
second property then replaces it. Properties 3 through 12 supply ten floats.
The separate float at character offset `+0x3c` starts at one.

The allocation scope, soldier game object, weak observation and script
registration follow the same conventions as `CreateGerman`. The new bot
starts at height 1,000, receives event 41 before AI setup, and copies its
AI team into the flag-team field only in team deathmatch. The
[PowerPC fixture](../tests/test_gameplay_setup.py) distinguishes the slot,
character selector, model and runtime identifier and compares the observed
call order with stubbed scene and script services.

### Bot manager and AI construction

The manager constructor at `0x8028152c` establishes the number and stride
of each initialized array. Eight machine-gun records hold three vectors
each. The following loops initialize 32 camping points, 64 look targets
and two further arrays of 32 records each. The last two arrays have a
32-byte stride and a vector at the start. Their purpose is unknown.
Default construction writes only the homogeneous vector components.

The threat evaluator at `0x800f38e8` stores the owner, physics and script
pointers before constructing fifteen embedded threats. Each 64-byte slot
then receives zero for its use flag and score. The initial word points
to the table at `0x802e8210`, whose sole function entry is the evaluator
destructor. `ThreatEvaluationDispatch` models that leading table pointer.
The name and the use of inheritance to express this layout are reconstruction
choices. The original class hierarchy is unknown.

The 92-byte player filter constructor at `0x800d95cc` matches. It initializes
the base filter, allocates 1,856 bytes with the original source label and
passes the filter to the player AI constructor. The [shared storage helper](../include/game/AIFilterStorage.h)
selects a separate allocation for the player. For soldiers and tanks, it
rounds the address after the 20-byte filter up to a 16-byte boundary. Tests
exercise all four word-aligned offsets within that boundary. The storage
policy and helper name are reconstruction choices. The existing filter
destructor supplies the dispatch table. The isolated tests in
[`test_gameplay_setup.py`](../tests/test_gameplay_setup.py) check all three
constructors, including untouched storage in the manager's arrays and the
address of each embedded threat.

## AI object and module lifetimes

The GR8E69 constructor and destructor of `CAIObject` at `0x800d99c8` and
`0x800d9bc0` verify for 504 and 212 bytes. The construction views in
`AIObjectConstruction.h`, `AIModuleConstruction.h` and
`AISoldierConstruction.h` group fields by member initialization and
destruction order. Unknown spans describe storage in the enclosing object.
Member names, inheritance and the grouping of the match lists are inferred.

The script's game object supplies a scene node by virtual call. Physics,
targeting, locomotion, area pathfinding, spline pathfinding and the activity
zone start at offsets 32, 160, 432, 560, 752 and 832. Targeting receives a
pointer to the parameters at 1568. Each of four 32-entry behavior lists starts
with count zero. Two vectors at `+0x5a0` and `+0x5b0` also initialize xyz to
zero after the usual fourth component. The three sight ranges start at 70
and the angles at 45. Four pointers at 1772 address successive 12-byte
records at 1788. Destruction logs the event, clears the target, removes
the object from the global list and cleans up the A* walk before member
teardown. The variadic `AI::Log` has an empty body in this build.

Player, tank and soldier constructors read the script from the filter at
`+8`. The 3,536-byte soldier wires eleven behaviors to itself. The first
two lists both receive lead, follow, scripted, grenade and polemine. The
first count is four, leaving the last pointer inactive. The other counts
are five, seven and ten. Destruction stops and releases the active behavior
at 888 before destroying members in reverse order. The player destructor
forwards its deletion selector to the base. Tank and soldier use the base
destructor without deletion and handle their own low-bit delete request.

The module unit owns the 24-byte `_vt.9CAIModule` at `0x802e7988`.
The SN compiler emits the implicit spline and area pathfinding destructors
at `0x80283aa4` and `0x80285d74` through their respective implementation
units, including the 40-byte weak tables at `0x802e7b98` and `0x802e8098`.
The destructors release the traversal and solution list members respectively.
`CAIStatus::SetVarValue` clears slot zero before storing 15 into slot 11.
No bounds check is visible. [Lifetime fixtures](../tests/test_ai_lifetimes.py)
compare nonzero storage, callback order, active lists and deletion modes in
isolated PowerPC execution with stubbed calls.

## Cover point height

`CCoverPoint::FixHeight` at `0x800e2324` verifies for 552 bytes and 160 bytes
of constants. Its `AutoAdjustToGround` cache follows the Style and Team
guards. The C++ symbol labels bind to `CoverPoint.cpp` record 1006 via
`local_externals`. Both `auto_adjust_offset.6514` at `0x8031cf30` and
`_.tmp_2.6515` at `0x8031cf34` remain in the original BSS. Compiling just
the third lookup as a new local static would give it the first guard name.

When enabled, a 200-unit sweep checks for geometry. A downward hit strictly
between 0.1 and 1.0 lowers the point by the hit distance less 0.01. Only
a downward miss of -1 permits an upward probe. An upward hit below 1.0
raises the point by that distance plus 0.01.

## Movement comparisons

[`CBotObject::RetreatForHealth`](../src/ai/BotRetreatHealth.cpp) matches
all 164 code bytes at `0x8009898c`. The local pair contains the current
enemy pointer and a null terminator. ProDG allocates the pair together
and uses r9 for the pointer load at +0x24 and the comparison at +0x28.
It eliminates the initialization of the second slot. A scalar or a
one-element array uses r0 instead. This is an inferred local variable,
with no evidence of a second enemy read or an array in the original
source.

GR8E69 samples health, then compares `enemyInView` to null without
dereferencing it. Both branches in the reconstruction apply the same
inline health test. ProDG's final jump optimization merges those tests
and leaves the pointer comparison in place. The floating-point comparison
overwrites its result before any branch uses it. The original purpose of
that check and the zero adjustment is unknown.

The health check adds zero times 0.5 to the sample in a fused operation,
then divides by maximum hit points. A ratio at or above
`0.65 * (1 - skills[1])` prevents a retreat. Otherwise, the low 12 bits
of the random result must be below the static chance of 32 at `0x802c2380`.
The 16-byte constant pool at `0x8029dcb8` matches in full.

`CAILaggedVector::Update` copies xyz only. All 36 bytes match, including
the [72-byte frame](Build.md#stack-frames-with-unknown-locals). The test
checks the backchain, the untouched fourth component and the remaining
object storage. `CFloodSearch::AddConnectedAreas` now matches. It rechecks
the link count and the overall limit, masking node indices to 14 bits.
[Gameplay fixtures](../tests/test_gameplay_geometry.py) exercise these
paths and the cover height guard, sweeps and thresholds with stubbed calls.
They do not establish in-game equivalence.
