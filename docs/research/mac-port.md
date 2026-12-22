# Future Mac port · gameplay proposals

[AI and navigation evidence](mac-port-ai.md) · [Player reports and mission tests](mac-port-player-reports.md) · [Isolated tests](../../tests/test_mac_port_ai.py)

**Preserve the original as a playable reference.** A future port could offer
Classic for original mission rules and timing, Enhanced for individually
switchable fixes, and Remix for new encounters and challenges. These are
working names and design proposals. No gameplay change belongs in the
matching target. Codex assisted with this research.

Keep resolution, remapping, controller support and accessibility available
across modes. Give variants separate records and mark the active rules in
saves and replays. Test a return to Classic after every option change. Keep
original checkpoints, medals and secrets usable without enabling variants.

The [campaign tests](mac-port-ai.md#running-the-campaign-tests) give Classic
a reference for [pathfinding on both discs](mac-port-pathing.md) and
[hit credit through medal award](mac-port-hit-credit.md). Keep their original
expectations when writing separate Enhanced tests.

## Suggested order

| When | First experiment | Evidence to advance |
| --- | --- | --- |
| Before changing AI | Record original update cadence and replay the [hearing and threat tests](mac-port-ai.md#hearing-and-alert-state). | Two simultaneous sounds can be traced to specific listeners and script actions. Changing display refresh leaves simulation decisions stable. |
| When missions run | Reproduce the [tank](mac-port-player-reports.md#escort-tank), [hotel](mac-port-player-reports.md#hotel-exit) and [fire](mac-port-player-reports.md#shipboard-fire) reports from fresh starts and saves. | The first failing condition is known. A negative control shows that required objectives cannot be skipped. |
| When movement is observable | Test [Pistol Pete](mac-port-player-reports.md#pistol-pete), [buddy obstruction](mac-port-player-reports.md#buddy-obstruction) and [reinforcements](mac-port-player-reports.md#cleared-ground-and-reinforcement-waves). | Actors reach their goals without blocking the player or appearing in a watched area. Objective order and counts survive reload. |
| When scoring is observable | Replay [Gunny and the player shotgun](mac-port-hit-credit.md#live-replay) near the 75% and 85% cutoffs. | Each qualifying shot at a single target receives one credit under Enhanced rules. Damage events, Classic records and existing medals survive the change. |
| When both players can finish a section reliably | Try one optional encounter and one two-player finale compartment. | Players can describe how their decisions changed the encounter. Either player can advance it without losing the other at a transition. |

## Campaign experiments

**Singapore Sling.** Build on the [stealth replay](mac-port-player-reports.md#singapore-sling).
A witness investigates a noise, then tries to warn a second patrol. Give the
player a visible opportunity to interrupt the warning. On a successful alert,
defenders cover the return route. Losing sight starts a search around the
last confirmed point. Test quiet, interrupted and alerted runs through the
same hotel sequence. Keep the meeting and the escape available in all three.

**Pistol Pete Showdown.** The [GameCube replay guide](https://gamefaqs.gamespot.com/gamecube/589737-medal-of-honor-rising-sun/faqs/32033)
describes a machete shortcut up the hill. Try letting the squad hold the trail
while the player flanks the emplacement. Take either route first, double back
and reload after the split. The same demolition must remain reachable, and
a late-arriving buddy must never re-arm a cleared encounter.

**Finish co-op together.** [Player reviews](https://www.neoseeker.com/mhonor-risingsun/user_reviews/)
and a [GameCube co-op playthrough description](https://www.youtube.com/watch?v=amtBzjVQ6BU)
report the missing final mission. Identify the live co-op code and inventory
the relevant discs before planning *Supercarrier Sabotage*. The
[current target](../initial-audit.md) covers one executable and several
[co-op calls](../../src/script/coop_triggers.cpp) are stubs there.
First test [safe separation and regrouping](mac-port-player-reports.md#human-co-op-and-multiplayer-bots).
Then try one compartment with interchangeable objective and covering roles.
For the escape, test limited pilot steering and a rear gunner. Swap roles,
kill either player before a transition and reload. Both players must regain
control and receive completion credit exactly once.

## Local multiplayer

Players remember [team matches with family](https://www.reddit.com/r/MedalofHonor/comments/zyz8vw/),
[Shima Field](https://www.reddit.com/r/ps2/comments/18ko0vw/who_else_put_a_lot_of_hours_into_this_game/)
and [two versus five against bots](https://www.reddit.com/r/2000sNostalgia/comments/1iujdnw/).
Keep the original bot personalities available.

- Save teams, [bot slots](frontend-mp-bots.md), weapons, map rotation and
  rules as a named preset. Try instant rematches and a best-of-five series.
  Reload a preset after a restart and verify every slot, score and team.
- Prototype one [player viewport](../GameLoop.md#players-and-teardown) per
  display sharing a single simulation. Unplug a controller and a display
  mid-round. Fall back to split screen with stable player assignments and
  no duplicate simulation updates. Treat LAN with optional bot fill as a
  separate experiment and test join, disconnect and host loss.
- Try a short press-box defense round with an approach through the tunnels.
  Swap sides after each round. Check both routes with bots, compare travel
  time to the objective and verify that no spawn is in a direct firing lane.

## Other ideas and acceptance tests

| Opportunity | Proposed experiment | How to test it |
| --- | --- | --- |
| More useful medals | [Players describe accuracy rules discouraging automatic fire](https://www.honestgamers.com/4065/playstation-2/medal-of-honor-rising-sun/review.html). Check [hit credit](mac-port-player-reports.md#hit-feedback-and-accuracy) first. Show the exact shortfall after a mission and offer a hint at the next save radio on replay. Try separate rescue, stealth and partner-protection commendations. | Compare original thresholds just below, at and above each cutoff. Optional awards must never change Classic medals or unlocks. |
| Readable night missions | [Night visibility](https://www.thexboxhub.com/remembering-medal-of-honor-rising-sun-starts-off-great-but-soon-loses-its-momentum/) and [terrain seams](https://www.nintendoworldreport.com/review/4202/medal-of-honor-rising-sun-gamecube) warrant scene-specific checks. Use lighting and motion to guide the eye. | Compare the same lookout on bright and dark displays and at wide aspect ratios. Preserve fog, hidden boundaries and AI sight ranges. |
| History and music archive | Offer chapter maps, captions and a player for quiet and combat cues. Check the [platform-specific extras](https://gamefaqs.gamespot.com/gamecube/589737-medal-of-honor-rising-sun/faqs/32033) against both discs. | Index only material present in the user's local data. Handle missing media, cancel playback and resume the same scene and audio state. |
| Mission editing | Start with patrol routes, objectives, trigger conditions and reinforcement entrances. Share edits as references to locally imported data. | Reject a disconnected mandatory objective, a missing co-op start and an invalid trigger. Round-trip a valid edit and remove it without changing the original. |
| Griffin afterword | [Players remember the unresolved story](https://www.reddit.com/r/nostalgia/comments/1231bbd/). Offer an optional historical note on [the planned sequel](https://www.gamesradar.com/franchises-were-one-and-done/). | Keep the original credits and ending intact. Label any community-written continuation separately and verify players can skip it. |

Keep findings from other releases and new design ideas separate from
[verified source progress](../Progress.md). Each proposal can be evaluated
independently when the corresponding part of the port is playable.
