// AI-assisted reconstruction from GR8E69 with CC0 Frontline research.
// See docs/research/frontline-gameplay.md.
#include "CameraShake.h"
#include "AIBot.h"
#include "CDBObject.h"

extern int g_bInMultiplayerMode;

class CClsnConstraintsBase {
  public:
    void AddConstraints(const CCollision &, bool);
};

void CPlayerObject::OnCollision(const CCollision &collision) {
    bool first = collision.first == this;
    ISceneNode *other = (ISceneNode *)(collision.first != this ? collision.first : collision.second);
    if (g_bInMultiplayerMode && other->AsBotObject() && !other->AsBotObject()->fireBlockState)
        return;
    if (other->GetCollisionId() == 14) {
        HitPickup((CStaticObject *)other);
        return;
    }
    if (other->AsBullet())
        return;
    float speedSquared = acceleration.LengthSquared();
    if (!other->AsSoldierObject() || !(speedSquared <= 0.002f * 0.002f))
        ((CClsnConstraintsBase *)constraints)->AddConstraints(collision, first);
    float sign = first ? -1.0f : 1.0f;
    if (!other->AsSoldierObject() && !other->AsPlayerObject()) {
        for (SClsnContact *hit = collision.contacts; hit; hit = hit->next) {
            const CDBTri *surface = (const CDBTri *)hit->feature;
            if (hit->separation >= 0.0f)
                continue;
            if (!(sign * hit->normal.z <= 0.642f)) {
                pathBits.peekAllowed = 1;
            } else if (surface) {
                if (CSurfaceType::IsClimbable(surface->surface, surface->flags >= 0) &&
                    !(hit->normal.z <= 0.01f))
                    pathBits.peekAllowed = 1;
                else if (!(sign * hit->normal.z <= 0.01f))
                    pathBits.bit29 = 1;
            } else if (!(sign * hit->normal.z <= 0.01f)) {
                pathBits.bit29 = 1;
            }

            if (other->AsWorldObject() && !(hit->normal.z <= field_d40)) {
                field_d40 = hit->normal.z;
                surfaceSound = surface ? CSurfaceType::GetSoundIndex(surface->surface, surface->flags >= 0) : 40;
                if (g_bInMultiplayerMode)
                    ((CAnimObject *)body)->field_2c0 = surfaceSound;
            }

            if (!(field_28c <= 0.0f) && !(hit->normal.z >= 0.0f)) {
                if (pathBits.crouching && flags.canCrouch) {
                    if (hit->normal.z < -0.28f || !(hit->separation >= -0.02f)) {
                        field_28c = -field_28c;
                        UpdateHeight(field_10c8);
                        BeginCrouch();
                    }
                } else if (hit->normal.z < -0.28f || !(hit->separation >= -0.02f)) {
                    field_28c = -field_28c;
                    UpdateHeight(field_10c8);
                    field_28c = 0.0f;
                }
            }
        }
    }
    pathBits.unknown_31 = 1;
}
