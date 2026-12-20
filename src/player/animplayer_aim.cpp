// AI-assisted GR8E69 reconstruction. See docs/PlayerObject.md.
#include "PlayerMatrixInit.h"
#include "BasisRotation.h"
extern int g_bInMultiplayerMode;
static inline const CMatrix &View(const CPlayerObject *player) {
    return *reinterpret_cast<const CMatrix *>(reinterpret_cast<const unsigned char *>(&player->clip) +
                                              0x50);
}
static inline CVector3 Position(const CPlayerObject *p) {
    CVector3 v = View(p).GetPos();
    return v;
}

static inline void Add(CVector3 &v, const CVector3 &a, const CVector3 &b) {
    v.Set(a.x + b.x, a.y + b.y, a.z + b.z);
}
void CAnimatedPlayer::GetAimTarget(CVector3 &out) const {
    CVector3 direction = View(player).GetFront();
    direction *= 10.0f;
    if (g_bInMultiplayerMode && player->pathBits.meleeImmune) {
        CMatrix matrix;
        CMatrix &m = InitMatrix(matrix);
        m.BuildRotZ(player->field_e2c);
        CVector3 right = matrix.GetRight();
        m.Rotate(right, player->field_e20);
        RotateYaw(matrix, player->field_e1c);
        direction = matrix.GetFront();
        direction *= 10.0f;
    }
    Add(out, Position(player), direction);
}
