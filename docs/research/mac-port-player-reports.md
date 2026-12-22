# Mac port research · player reports and mission tests

[PowerPC observations](mac-port-ai.md) · [Test source](../../tests/test_mac_port_ai.py) · [Port proposals](mac-port.md)

**Live mission replays remain open.** Reviews and player recollections identify
places to look. The [campaign tests](mac-port-ai.md#running-the-campaign-tests)
exercise original GameCube routines with data from both US GR8E69 revision 0
discs. No player report here has a confirmed cause in that executable.
A PS2 forum, an Xbox playthrough and a GameCube review can describe
different builds. Unknown platforms are left unspecified.
Repeated posts by one player count as a single report. Codex assisted with
source review and test design.

Start with progression failures. An escort that cannot finish or a door that
stays shut costs the player a replay. For a small, repeatable experiment with
a known code path, start with the two-listener test in Singapore.

| Player experience | Replay |
| --- | --- |
| Progression stops | [Tank](#escort-tank) · [Hotel](#hotel-exit) · [Shipboard fire](#shipboard-fire) |
| Squad movement | [Trees and walls](#pistol-pete) · [Blocked doors and shots](#buddy-obstruction) |
| Combat feedback | [Hit credit](#hit-feedback-and-accuracy) · [Gunners](#mounted-guns) · [Reinforcements](#cleared-ground-and-reinforcement-waves) |
| Encounter design | [Stealth](#singapore-sling) · [Hill ambush](#hill-ambush) · [Temple](#temple-garden) |
| Two players | [Co-op tether and bot challenge](#human-co-op-and-multiplayer-bots) |

## Capture the first divergence

1. Identify build, disc, mission, checkpoint, difficulty, mode, player count,
   executable and any emulator settings. Record a fresh run and a reload from
   a disposable copy of the same save. Save inputs and random seed if available.
2. Replay with one variable changed. Log simulation tick separately from render
   frame, actor ID and lifetime, script and state, triggering event, objective
   flags, target, path mode, waypoint and position. Capture both views in co-op.
3. Compare the last successful action with the first missing or unexpected one.
   A useful result identifies the actor, failing condition and a control where
   it succeeds. If a symptom cannot be reproduced, record that outcome too.
4. Keep raw captures local under ignored `scratch/`. Record the smallest
   reproducible input and expected values in a test. For any future port fix,
   replay Classic and Enhanced from the same state. Check progression, save
   round trip, medals and optional objectives before enabling it.

## Escort tank

**Reports.** [r/MedalofHonor](https://www.reddit.com/r/MedalofHonor/comments/lifbcq/)
recalls a stopped escort tank. In [r/gaming](https://www.reddit.com/r/gaming/comments/kl4xjz/)
a PS2 player specifically describes a town gate the tank would not pass.
Another PS2 player recalls no such difficulty. The precise mission, gate and
mode need confirmation.

**Disc evidence.** [Three samples in Fall of the Philippines](mac-port-pathing.md#escort-tank-triggers)
identify a possible handoff between two tank objects. Record both identities
and the order in which the player enters and leaves the two triggers.

**Replay.** Cross the gate before and after the tank. Clear enemies early and
late. Block the lane briefly, leave it free, then reload before the gate. In
co-op, put one player on each side. Log the last move order, door animation,
collision state, next script event and the tank's actual movement mode.
[Tank update](../../src/ai/AITankUpdate.cpp) distinguishes idle (0), spline
(1), A* (2) and arbitrary point (3). Only investigate `test_stall` on an
active A* walk and `test_network` at a network crossing.

**Proposed fix and pass condition.** A missing order calls for a trigger that
can safely be retried. A blocked moving tank needs a reachable approach and
a retry of the pending order. A purposeful wait needs a visible instruction.
The tank must clear the gate once and issue the next objective once, with
no bypass of a required fight or demolition.

## Hotel exit

**Reports.** After the summit in Singapore Sling, a [PS2 player](https://forums.neoseeker.com/5335/t497091-help-with-singapore-sling/)
reports taking the reel and finding the kitchen route shut. The
[second post](https://forums.neoseeker.com/5335/t497216-medal-of-honor-rising-sun-singapore-sling/)
is the same account. An [earlier thread](https://forums.neoseeker.com/5335/t309293-hotel-escape/2.htm)
includes failed reloads, success after restarting and a player who overlooked
a door by the bar. The [walkthrough](https://gamefaqs.gamespot.com/gamecube/589737-medal-of-honor-rising-sun/faqs/27122)
suggests checking the slide reel. These are competing explanations.

**Replay.** Mark the exact door and side of approach. Compare taking and
leaving the reel, using both staircases, running straight through, saving
without reloading and loading the nearest save. Check the actual reel flag,
[objective writes](../../src/script/set_objective.cpp) and
[queries](../../src/script/objective_queries.cpp), trigger identity, guard
conditions, lock state, collision and geometry.

**Specific trace.** [Save](../../src/shell/gamesettings_storesavedata.cpp)
and [restore](../../src/shell/gamesettings_restore_serialized.cpp) process
objectives before triggers. `test_checkpoint_triggers` verifies that both
[trigger walks](../../src/bpd/property_setup.cpp#L298-L312) send event 422 to
each non-null script. Capture serialization mode (1 save, 2 load) and door
state on each call, then after restore resets mode and sends message 393.
Whether the door subscribes and which fields persist are open.

**Proposed fix and pass condition.** If state diverges on load, restore or
recompute the door from the established prerequisites. If the right exit
already works, add a route cue or a reminder about the missing item. With
identical prerequisites, the same exit must work before and after reload.
Never unlock every door or auto-complete a missing objective.

## Shipboard fire

**Report.** The same [PS2 player](https://www.reddit.com/r/gaming/comments/kl4xjz/)
also recalls being unable to extinguish a shipboard fire. First identify
which fire and whether the player or a scripted character should put it out.

**Replay.** Compare short bursts and a continuous spray from the same position,
before and after the enabling dialogue or trigger and across a reload.
[PS2 script research by kyleckroeger](ps2/runtime-rules.md#7-behaviour-scripts-fires-and-the-cutscene-camera)
describes `FireTrigger`, a hit handler (40), a field check for 28, health
and two messages (390/391) controlling whether hits count. The interpretation
of 28 as extinguisher damage is tentative.

**GameCube control.** `test_static_hit_type` confirms that [projectile ID 14](../../src/bullets/ProjectileScriptType.cpp)
produces script type 28 through [static-object event 40](../../src/scene/StaticObjectBullet.cpp).
Projectile ID 28 produces type 2. `test_soldier_hit_direction` also shows that
a soldier ignores the first type. Record both IDs and the actual receiving
class. None of these observations identifies the ship's fire script or weapon.

**Proposed fix and pass condition.** Distinguish missed collision, ignored
hits, depletion without a completion message and another character taking
over. Correct only the failed transition. An eligible fire must extinguish
and advance once. Nearby decoration and deliberately gated fires must stay
unaffected.

## Pistol Pete

**Reports.** [Nintendo World Report on GameCube](https://www.nintendoworldreport.com/review/4202/medal-of-honor-rising-sun-gamecube)
describes both sides stuck behind trees and running against walls in Pistol
Pete Showdown. A [PS2 player review](https://www.neoseeker.com/mhonor-risingsun/user_reviews/26967/)
also describes soldiers caught behind trees, without specifying that mission.

**Disc evidence.** The [cave tests](mac-port-pathing.md#pistol-pete-cave-routes)
reached three destinations in stages after single requests failed. The
[stall tests](mac-port-pathing.md#stall-recovery) distinguish a failed route
from an accepted walk whose actor stops moving. The fixtures impose the
obstruction, so tree collision still needs a live trace.

**Replay.** Follow a buddy and an enemy around the same tree from either
side. Pause at the obstacle, then walk in short bursts. Record intended
velocity, actual displacement, contact normal, current node and corridor
clearance. Compare same-node walks, cross-node walks and network changes.
Check `test_stall` and `test_network`. For followers, log [area entry and
exit](../../src/script/enter_buddy_teleport_area.cpp) before applying
`test_buddy`. An animation playing against a wall can indicate a collision
or steering problem even while the selected route is valid.

**Proposed fix and pass condition.** Try local clearance or a reachable
alternate waypoint first. Reset accumulated pauses only for real progress.
Hold the obstacle in place to ensure a genuinely trapped actor still recovers.
Both sides should round it without a visible jump, and the buddy must reach
the demolition sequence from either approach.

## Buddy obstruction

**Reports.** Players describe [a blocked doorway and an ally repeatedly
crossing a scoped shot at a tower](https://www.reddit.com/r/MedalofHonor/comments/lifbcq/).
A [PS2 review](https://gamefaqs.gamespot.com/ps2/589715-medal-of-honor-rising-sun/reviews/176689)
also describes allies ignoring incoming fire. Separate three reproductions.

**Disc evidence.** Start at [Supercarrier door LD06](mac-port-pathing.md#buddy-movement-at-doors)
to check the requested floor, then try the Singapore hotel as a control
where changing only the height left one failure. On backtracking, compare
[overlapping Guadalcanal zones](mac-port-pathing.md#overlapping-buddy-zones-on-guadalcanal)
with the ID the follower retains.

| Replay | Code and test | Proposed fix and pass condition |
| --- | --- | --- |
| Hold forward in a narrow door, release and bump again. | [Player collision](../../src/scene/SoldierOnCollision.cpp#L70-L78) calls the buddy behavior. `test_buddy_contact` shows the timer can extend without a second notification. Check who received event 268 and whether the destination was reachable. | Pick a reachable side step outside the doorway. Retry a failed move without a new event on every frame. Both actors pass without oscillation. |
| Aim at a tower from a stationary spot without touching the buddy. Repeat unscoped and from the opposite side. | Measure how long the buddy blocks the muzzle-to-target segment. A bump handler cannot by itself explain this case. Check [follow thresholds](../../src/ai/BuddyFollowBehavior.cpp) and the chosen formation point. | Penalize a sustained obstruction when a safe alternate position exists. Brief crossings remain possible. A buddy should never step into danger to clear the scope. |
| Expose one hostile, then interrupt sight, change the ally's order or start a scripted action. | Trace [sight](../../src/ai/AISoldierLook.cpp), state, threat, target assignment, [script firing request](../../src/script/ai_fire_at_current_target.cpp) and [weapon dispatch](../../src/scene/SoldierFireCurrent.cpp). `test_threat_events` covers only one kind of threat. | Restore a missing response only for a free, armed ally with a valid target and safe line of fire. Keep hold-fire and scripted tasks intact. |

## Hit feedback and accuracy

**Reports.** A [walkthrough author](https://walkthrough.freeola.com/game/6133/ps2/medal-of-honour-rising-sun.html)
describes repeated apparent hits with little reaction. A [PS2 reviewer](https://www.honestgamers.com/4065/playstation-2/medal-of-honor-rising-sun/review.html)
found accuracy-based medals particularly punishing with automatic weapons.
The [hit counter test](mac-port-ai.md#hit-credit-and-simulation-timing) isolated
a timing dependence. The [campaign scoring tests](mac-port-hit-credit.md)
then reproduced lost and excess credit through medal award. Raw IDs 21
and 22 are the NPC and player shotguns. Health and reactions remain open.

**Replay.** Disable cheats. Record shots fired, projectile ID, contact feature,
helmet result, damage sent, health before and after, animation, hit count and
recorded accuracy. [Replay Gunny's pellet followed by a player hit](mac-port-hit-credit.md#live-replay)
on the same enemy, then a different one. Compare two separated shots with pellets
from a single shot. Repeat near the timer boundary and across a frame hitch.
Check both the mission summary and the resulting medal.

**Proposed fix and pass condition.** If damage lands but the animation is
suppressed, improve feedback without changing damage. For inconsistent
credit, separate shooters and group pellets by shot. Expiring the
timer and count together still loses credit during the active window.
Separated eligible hits should count independently at all display rates.
A helmet block should remain distinguishable from a miss.

## Mounted guns

**Report.** A [player](https://www.reddit.com/r/MedalofHonor/comments/lifbcq/)
remembers hitting a gunner's hand and seeing him resume his post without
turning. A hit to a hand does not identify the attacker's bearing or the
event dispatched by the damage script.

**Replay.** Compare approaching from behind without firing, grazing the hand
and landing a clear rear hit. Repeat with a target already acquired and with
the gunner forced to the post. `test_soldier_hit_direction` separates [event
40's direction and contact feature](../../src/scene/SoldierBulletHit.cpp#L70-L132).
Log the damage event, [the script notification](../../src/script/arrived_at_mmg.cpp#L21-L26),
claim, hit flag, range branch, target, [score and retry](../../src/ai/MMGBehaviorScore.cpp).
`test_gunner` isolates the world-origin dependency. `test_rear_hit` shows a
separate working leave path when directly notified.

**Proposed fix and pass condition.** Correct gun-relative distance only for a
confirmed proximity failure. Repair missed notification or premature return
separately. Equivalent flanks should agree across the map, a recognized rear
hit should interrupt the post, and normal frontal fire should preserve it.

## Cleared ground and reinforcement waves

**Report.** [N-Europe](https://n-europe.com/reviews/medal-of-honor-rising-sun/)
describes enemies emerging from a cleared shed and a wave on taking a mounted
gun. The report does not identify the mission or actor identities.

**Replay.** Clear the area, watch the entrance and wait. Then repeat with
the gun mounted, dismounted and mounted twice. Keep a second observer on the
shed when possible. Record actor lifetime, creation tick, parent trigger,
position changes, render visibility and first damage tick.

| First difference | Suspect and control | Proposed fix and pass condition |
| --- | --- | --- |
| A new actor appears. | Trace the spawning script and wave ID. [Enemy count](../../src/script/enemy_count.cpp) adjusts accounting only. | Stage reinforcements behind a plausible entrance with an audible approach. A one-shot wave must fire once across remounts and reloads. |
| The same actor jumps. | Follow `test_stall` into the partial [soldier update](../../src/scene/SoldierBeginUpdate.cpp#L56-L64) and [pending move test](../../tests/test_scene_impacts.py). Check [emergency teleport](../../src/script/emergency_teleport.cpp) independently. [The fallback test](../../tests/test_script_actions.py) places the actor ten units above the player when all four probes fail. | Retry reachable positions outside both cameras. Preserve escort and objective triggers. Never relocate into a watched, cleared room. |
| An existing actor becomes visible without a jump. | Compare first visibility, occlusion, animation and damage. A concealed survivor is another possibility. | Fix premature exposure or delayed drawing if reproduced. A newly exposed enemy should be readable before firing. Keep intentional ambushes viable. |

## Singapore Sling

**Reports.** A [PS2 player](https://gamefaqs.gamespot.com/ps2/589715-medal-of-honor-rising-sun/reviews/176689)
describes a quiet Welrod opening followed by sudden attack.
[GameCube reviewers](https://www.nintendoworldreport.com/review/4202/medal-of-honor-rising-sun-gamecube)
saw little lasting consequence to detection. A guard engaging locally and a
mission-wide alarm are separate outcomes.

**Replay.** On the docks, hold the patrol and route constant. Vary standing
versus crouching, light versus shadow, silence versus one shot, then two
spatially separated sounds in both orders. When disguise is available, draw
and holster the weapon away from witnesses. Capture the first transition
from unaware to engaged and the first actual change to the alarm flag.

1. **Sight.** Check [range modifiers](../../src/ai/AIObjectVisionSetup.cpp),
   observer and tested target. Apply `test_scripted_sight` only if two
   distinct non-AI targets are involved.
2. **Hearing.** Record actual noise kind and source. Compare `test_disguise_noise`,
   `test_noise` and `test_hearing_context`. Log the position at dispatch and
   the investigation point. Do not assume a Welrod shot uses 48 or 49.
3. **Response.** Check `test_threat_rank`, `test_threat_decay` and
   `test_threat_events`. Follow event handling to [alarm registration](../../src/script/alarm_registry.cpp)
   and [activation](../../src/script/is_alarm_activated.cpp). Verify that
   this patrol actually uses the alarm system.

**Proposed fix and pass condition.** Repair any demonstrated sensory error
first. In an optional variant give a witness time to investigate, signal and
bring a second patrol onto the return path. Compare an interrupted warning,
a completed warning and no witness. The alarm should change the route only
after confirmation. All paths must still lead to the summit and hotel exit.

## Hill ambush

**Report.** A [GameCube player review](https://gamefaqs.gamespot.com/gamecube/589737-medal-of-honor-rising-sun/reviews/97254)
describes sprinting past concealed soldiers on a howitzer hill. Some stop
shooting and face away. Confirm the exact emplacement before assigning a
mission or assuming this is the separate machine-gun hill in the review.

**Replay.** Walk, sprint and flank beyond the grass, stop just past the line,
then return. Log whether the actors are still active, their facing, target
kind, last-seen flag, [activity-zone radius](../../src/ai/AIActivityZone.cpp),
cover order and [firing state](../../src/scene/SoldierFireCurrent.cpp).
`test_memory_without_target` applies only if the remembered point survives
target loss. Check for a scripted end to the ambush before changing memory.

**Proposed fix and pass condition.** If facing is reset by a stale order,
let the rear guard turn or move to a valid fallback. If a zone is deliberate,
keep its boundary. A live guard should react to a visible player returning
within the defended area without tracking a hidden player or abandoning the gun.

## Temple garden

**Report.** An [Xbox player on Xbox 360](https://www.reddit.com/r/patientgamers/comments/nzv9mo/)
describes three sword attackers waiting to charge and scarce ammunition.
Backward-compatibility performance and timing need an independent GameCube
check.

**Replay and proposal.** Enter slowly, rush and retreat through the entrance.
Record each activation, [zone check](../../src/ai/AIActivityZone.cpp), route
and attack time alongside ammo on entry. If all three are scripted to charge,
treat variety as a design experiment. Try one attacker holding the exit and
two staggered approaches. Check that retreat, a low-ammo start and the return
route remain viable. Preserve the original timing in Classic.

## Human co-op and multiplayer bots

- **Separation.** [Nintendo World Report](https://www.nintendoworldreport.com/review/4202/medal-of-honor-rising-sun-gamecube)
  praised covering the tank but described a separation limit. [Players](https://www.reddit.com/r/gaming/comments/kl4xjz/)
  remember waiting for a partner to advance. Several [Disc 1 co-op built-ins](../../src/script/coop_triggers.cpp)
  consume arguments without performing the named action. Find the active
  executable and scene limits first. Test either player leading around a
  corner, dying or loading across a trigger. Relax the limit only where both
  cameras remain valid. Prompt for regrouping at genuine transitions and
  advance shared objectives once.
- **Bot challenge.** [Players like the challenge](https://www.reddit.com/r/gaming/comments/stegbq/)
  and remember [Harrison and two versus five on the baseball field](https://www.reddit.com/r/2000sNostalgia/comments/1iujdnw/).
  Use this as a regression case. Preserve original rosters and skill settings.
  Compare the same seed, teams and weapons at multiple display rates. Track
  acquisition time, burst intervals, friendly obstruction and hit rate via
  [partial aim logic](../../src/ai/BotAim.cpp), [bot firing](../../src/ai/BotShootEnemy.cpp)
  and [combat tests](../../tests/test_bot_combat.py). Keep campaign changes
  separate. Require identical simulation event order under an identical
  replay before offering optional difficulty changes.
