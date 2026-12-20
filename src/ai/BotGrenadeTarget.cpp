// AI-assisted reconstruction from GR8E69. See docs/research/bot-weapons.md.
#include "AIBot.h"

static inline void Scale(CVector3 &out, const CVector3 &v, float factor) {
    out.x = v.x * factor;
    out.y = v.y * factor;
    out.z = v.z * factor;
}

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

void CBotObject::ThrowGrenade() {
    static float LeadFactor = 10.0f;
    CVector3 target, lead;
    if (enemyInView && enemyInView->inView) {
        Scale(lead, enemyInView->displacement, LeadFactor);
        Add(target, enemyInView->position, lead);
    } else
        target = retreatFrom;
    ThrowGrenade(target);
}
