# Mounted machine guns, checkpoints and threats

AI-assisted reconstruction from GR8E69. Local field names describe observed
accesses. The symbols, branches and data addresses below are from Rising Sun.

## Mounted machine guns

The five entries in file record 1022 occupy 3,436 bytes of code. The shared
[behavior view](../../include/game/AIBehavior.h) names two additional fields,
the gun link at `+0x1c` and the horizontal angle at `+0x20`.

| Entry | Observed behavior |
| --- | --- |
| `0x800e2a18` | Recompute the heuristic, withdraw the previous bid and bid on an eligible trigger. A forced bid scores 100. The return value reports a transition between zero and nonzero scores. |
| `0x800e2c8c` | Claim the trigger, read `MMGLink` and the gun's `MaxHorizontalAngle`, cap the angle at 45 degrees and convert it to radians. The gun receives event 269 before the actor receives 336. |
| `0x800e3160` | Score 75 at distances through 4. Within 25 a more distant gun must lie inside its nearest path node, then scores `(25 - distance) * 1.76 + 31`. |
| `0x800e3260` | Scan the existing bid map for the nearest candidate strictly closer than 25. A forced choice skips claim, zone, team, facing and proximity checks. The path-network test still applies beyond distance 2. |
| `0x800e35f8` | Recheck ownership, hits from behind, target direction and player positions. The player loop compares the length of the player's position to 5 before normalizing the displacement from the gun. |

The two angular tests in the leave path compare the same dot product first
with the cosine of the configured angle, then with the cosine of a larger
angle. The wider tests and their timing branches are preserved even though
the first test can make the second one redundant.

## Buddy checkpoints

At `0x800e47a8` the cache scans 12-byte trigger records with flag
`0x08000000`. For each it allocates a 12-byte checkpoint, clears its reached
flag and saves it under `NodeID`. The last `IsFirst` entry selects the starting
ID. Following `NextNodeID` assigns order starting at zero. The original loop
assumes a valid terminating chain. The shared 20-byte field-name pool at
`0x802a368c` belongs to `ai_BuddyLeadBehavior`.

## Threats

At `0x800f3e78` the score begins with the threat type. Undirected threats
have this initial component capped at 2. The squared distance contribution
is capped at 10,000 before multiplication by 0.0001.

At `0x800f4260` the listener compares squared separation against squared
hearing range scaled by volume. An audible event constructs a threat in the
function-local static at `0x8031d040`. The compiler's first-use guard is at
`0x8031d060`. The script timer and the soldier's evaluation receive the same
pointer. The existing event mapper's return type is narrowed to match the
observed unsigned 16-bit timer argument. Its own code still matches exactly.

[Unicorn tests](../../tests/test_mounted_ai.py) check isolated calls with
stubbed dependencies. They do not simulate a running level.

## Tactical position search

At `0x800f3094` the current score is the baseline. The search samples eight
horizontal offsets from the original 64-byte table at `0x802c34a8`, raising
each candidate by 0.8. It only writes the output for a positive improvement.
The running minimum starts at 310 and survives compilation even though this
function returns only the improvement flag.
