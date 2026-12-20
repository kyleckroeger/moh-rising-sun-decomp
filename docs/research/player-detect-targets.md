# Multiplayer target detection

The AI-assisted reconstruction of `CPlayerObject::TargetFind::DetectTargets`
uses the GR8E69 `player.cpp` symbol at 0x800b9404, the target record layout
in `PlayerTargetFind.cpp`, and the matrix and projection patterns in
`PlayerFacing.h`, `MatrixProduct.h` and `PlayerAimTarget.cpp`. ProDG 3.8.1
reproduces the 2,296-byte function and the 28-byte float pool at 0x8029f4fc.
The translation offset is this file's local `g_CameraOffset`. Returning a
reference from the inferred matrix initialization helper keeps both the
local matrix and rotation temporary addresses live across their class
initialization checks.

The multiplayer caller in `PlayerAttemptUpdateFacing.cpp` passes the player
transform to the finder at player +0x1d30. The search builds a view from
the camera offset and negative pitch, transforms it into world space, and
projects candidates onto a 150-unit segment along the normalized front row.
A projection fraction below 0.01/150 or above 1 rejects a point, as does
a perpendicular distance above one unit.

Live bots and other players are checked separately. Both positions gain
0.6 in Z. Bot state 5 adds 1.25, taking precedence over the 1.5 addition
for a nonzero word at +0x1ce4. The player loop skips the owner and players
with bit 29 set at +0xd4c. Team equality sets the candidate flag to 1,
otherwise 2. The ranking value is perpendicular distance times projection
fraction.

The STLport sort spans all eight records. The collision loop stops when
the count runs out or the next weak reference is empty. A world collision
result of 1 for **any** candidate keeps the entire sorted list, even when
the first candidate was obstructed. If no candidate passes, the function
clears all targets. The separate ChooseTarget call consumes the first
record.

`tests/test_player_detect_targets.py` runs the original and native PPC with
controlled scene, rotation and collision callbacks. Projection, insertion,
sorting and clearing execute the game's routines. The cases cover an empty
scene, filtering, team and distance ordering, first and later unobstructed
targets and a fully blocked list.
