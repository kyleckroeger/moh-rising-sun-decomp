# Mac port research · Hit credit, accuracy and medals

[Campaign tests](../../tests/test_mac_port_campaign.py) · [Scoring cases](../../tests/mac_port/hit_credit.py) · [How to run](mac-port-ai.md#running-the-campaign-tests) · [Pathing](mac-port-pathing.md)

**A contact can reach the soldier and still cost the player a medal.** The original
scoring routines reproduced a lost hit at the 75% and 85% gold cutoffs using mission
data from both US GameCube discs. A different timing window gave three credits for one
shell. These tests supply contacts and observe event 40 at the victim script boundary.
Actual health loss, aim, animation and the frequency of these conditions in play remain
unverified. Codex assisted with the investigation and tests.

## Disc 1 · Gunny and the player

**Gunny and the player's Colt .45** give us a test in Fall of the Philippines (`1_2`)
and Midnight Raid on Guadalcanal (`1_3`). Both missions assign Gunny the NPC shotgun.
The probe starts at zero, processes 99 player shots with 74 contacts, then sends one NPC
shotgun pellet into a team 2 soldier. The player's 100th shot hits. Only the delay or
target changes. Both bonus objectives are complete, the player has taken zero hits and
the profile starts without this medal.

| Last player contact | Group counts sent to victim scripts | Hits / shots | Accuracy star | Medal text | Profile medal after completion |
|---|---|---|---|---|---|
| Same soldier, 100 ms later | 1, 2 | 74 / 100 | Silver | Hidden | Absent |
| Same soldier, 300 ms later | 1, 1 | 75 / 100 | Gold | Shown | Present |
| Different soldier, 100 ms later | 1, 1 | 75 / 100 | Gold | Shown | Present |

Both contacts generated event 40 with the same positive damage argument (5 in this
synthetic arm contact). The 100 ms same-target case loses **one hit and one left-arm entry**. The
shots-fired counter still increments. The cumulative-statistics routine also stores 74 instead of 75.
An existing medal stays earned. The M1 Garand and Thompson showed the same timing effect
after an NPC shotgun hit. Pairs of ordinary player shots alone counted correctly under
both mixed update schedules.

### Why credit disappears

The [soldier collision handler](../../src/scene/SoldierBulletHit.cpp#L75-L87) starts a
0.25-second timer on a shotgun contact. While positive it groups other projectiles
hitting this soldier, even across shooters and weapons. The [credit
condition](../../src/scene/SoldierBulletHit.cpp#L135-L140) runs after the event and
requires a count of at most one. Gunny's pellet takes the first position without earning
player credit. The player's bullet gets position two.

The [rating routine](../../src/shell/gamesettings_calculatelevelstats.cpp#L88-L141) uses
integer division of `100 × hits / shots fired`. Disc 1 levels `1_2` through `1_5` set
bronze, silver and gold at 50%, 65% and 75%. All three categories must earn gold. These
levels require two bonus objectives and fewer than 100 hits taken in `1_2`, fewer than
50 in `1_3` through `1_5`. The [results
screen](../../src/frontend/handler_stats_screen.cpp#L138-L165) and level epilogue agree.
The difference costs a new medal only when it crosses the cutoff and the other
requirements are met.

## Two additional shotgun timing failures

The [earlier test](mac-port-ai.md#hit-credit-and-simulation-timing) used raw projectile
21. The campaign weapon tables identify 21 as the NPC shotgun and 22 as the player
shotgun. Both [map to script type
1](../../src/bullets/ProjectileScriptType.cpp#L20-L27). Each expends one round and
requests 12 projectiles. The four tested Disc 1 layouts have no identified player
shotgun pickup. Player shotgun contacts there isolate the mechanism. Disc 2 provides two
placed pickups for a [live replay](#live-replay).

* **Exact zero can suppress a later shell.** Two player shells hit the same soldier 61
  ticks apart, beyond the 55-tick value observed after firing. One tick here is 1/60
  second. Each schedule has 30 updates. The first seven are
  `2 2 2 3 2 2 2` or `2 2 2 2 3 2 2`, followed by 23 updates of two ticks. The first leaves about −7.45 × 10⁻⁹
  seconds at tick 15 and clears the group on the next update. The second lands at zero,
  where the [update](../../src/scene/SoldierBeginUpdate.cpp#L85-L90) leaves the previous
  count intact. The second shell loses credit even at 601 ticks. Three pellets per shell
  gave the same result. Steady 30 and 60 Hz updates cleared the group before the next
  shell at tick 62. Ordinary bullets still count at exact zero.
* **A negative timer can overcount.** In a separate test, three pellets from one player
  shell hit after an NPC shotgun contact. The player earned no credit at 14 ticks,
  three hits at 16 ticks and one at 18 ticks. At tick 16 the timer was briefly negative, so no pellet
  started a new group. With 72 prior hits, that gave 75% and a medal instead of the 73%
  from one credit.

## Disc 2 · Player shotgun

`PlayerShotgun.crp` appears on `Shotgun` in In Search of Yamashita's Gold (`1_7`) and
`ShotgunPlayerWeapon01` in A Bridge on the River Kwai (`1_8`). Both missions set the
accuracy stars at 60%, 75% and 85% and require two bonus objectives for gold. The
hits-taken gold limits are strictly below 50 and 90 respectively.

In each mission, start at 83 credited hits in 98 shots, then land three pellets from
each of two shells on the same soldier. Both update schedules end with a zero timer
before shell two. The remaining count determines the results.

| Schedule | Count before shell two | Event 40 counts by shell | Final accuracy | New medal in memory |
| --- | ---: | --- | --- | --- |
| Cleared | 0 | 1, 2, 3 then 1, 2, 3 | 85/100, gold | Yes |
| Exact zero | 3 | 1, 2, 3 then 4, 5, 6 | 84/100, silver | No |

## What ran

`test_hit_credit_and_medals` runs the verified original `MOH3RDVD.ELF` in Unicorn. The
[reader](../../tests/mac_port/disc.py) checks each disc against this target. The 53 Disc
1 and four Disc 2 cases check credit, screen values, ratings, in-memory medals and
cumulative totals. Optional local traces also record timer values and event counts. No
game data or saved profile is bundled.

* The probe walks the GameCube BPD class and object tables. `WeaponSlot1` resolves to
  `NpcWpn_shotgun.crp` on `AO_Buddy_Gunny_Bridge`, `AO_Buddy_Gunny_Tank_Gag_02`,
  `AO_Buddy_Gunny_Tank_Town_Square` and `NPC_Ally_Gunny_01`. It checks weapon IDs and
  projectile counts across all three difficulty tables and uses medium weapon records
  for firing.
* It supplies the fire animation opcode, checks event 126 against `Player.sin`, then
  dispatches the first five instructions of that handler from `Player.cbs`. Original VM
  routines call `UpdatePlayerStats` and `PlayerFireMyWeapon`. Weapon update and firing
  code request the projectiles. Selected contacts go through the original projectile and
  soldier collision handlers.
* The game loads level tuning, computes ratings, formats screen text, runs the
  completion epilogue and checks the profile with `HasMedal`. The probe separately
  invokes cumulative statistics twice to check that the delta is applied once.
* Each shot starts with a ready weapon. The harness supplies actors, firing decisions,
  contact geometry, objective state and the completed-level flag. It intercepts bullet
  allocation, script dispatch, some animation and sound services, and UI output. It
  never writes a memory card. Natural overlap frequency, AI aim, collision filtering
  before contact, victim survival and complete script behavior remain open.

## Live replay

Use a disposable single-player save in either Gunny mission. In a debugger, log the
soldier and projectile pointers at `0x800bed0c` (r3 and r4). Record the projectile type
at projectile + `0xc4`, the timer at soldier + `0x10f8` and count at + `0x10fc`. Follow
the same living enemy through an ally pellet and a player hit. Verify the shooters,
event 40, actual HP, `Set_shotsFired` at `0x8016d9f4` and `Set_hits` at `0x8016da1c`.
Repeat after the timer clears or aim at another soldier. At completion compare
`CalculatePerformanceRating` at `0x8016f190`, the displayed accuracy, `AddMedal` at
`0x8016e87c` and a reloaded profile. Addresses apply to this executable only.

For Disc 2, collect the shotgun in either mission and record the actual update deltas
around each shell. Compare separated shots on one surviving enemy and on different
enemies. Check counters before and after the 15-tick boundary. Confirm both screen text
and the medal after a save reload. Follow the [feedback
replay](mac-port-player-reports.md#hit-feedback-and-accuracy) separately for missing
collision, damage or reactions.

## Proposed Mac port fix

Keep the observed rules available in Classic. In Enhanced, group eligible **statistics**
by shooter and shot ID. Preserve per-pellet damage and script events, and keep separate
targets independent until multi-target credit has its own tests. Clearing timer and
count together at or below zero fixed both expiry cases in disposable test memory, but
left the 100 ms ally case unchanged.

* An ally's pellet must leave a qualifying player hit eligible, even on the same target
  within 250 ms.
* Each of two separated shells must count once on a single target across mixed and
  steady update schedules. Three pellets from one shell must never earn three credits
  there.
* Check both sides of each medal cutoff, one missing bonus, the exact hits-taken limit
  and a previously earned medal. Preserve the original thresholds and keep cumulative
  totals unchanged on repeated rollup. Verify the four-shot control moves from 2/4 to
  3/4 when the lost hit is restored.

These are acceptance criteria for the future port. No change to the matching target is
needed to reproduce the baseline.
