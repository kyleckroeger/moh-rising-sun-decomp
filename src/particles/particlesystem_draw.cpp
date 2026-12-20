// AI-assisted reconstruction from GR8E69. See docs/ParticleRecipes.md.
#include "ParticleRecipe.h"
#include "DrawContext.h"
#include "Screen.h"
#include "ParticleClock.h"

static inline void PostMultiply(CMatrix &m, const CMatrix &o) {
    CMatrix::s_TempMat = m;
    m.Multiply(o, CMatrix::s_TempMat);
}
void CParticleSystem::BeginUpdate(float dt) {
    unknown_15c += dt;
    if (flags.unknown_31) {
        if (subject) {
            CMatrix world;
            CMatrix &m = world;
            if (!CMatrix::s_ClassInit)
                CMatrix::InitClass();
            ((ISceneNode *)subject)->GetTMLocalToWorld(m);
            if (attachMatrix)
                PostMultiply(m, *attachMatrix);
            PostMultiply(m, matrix100);
            SetTMLocalToWorld(m);
        }
        // Advance the seed for each emission that left the lifetime window.
        float lifetime = GetParticleLifetime() * CScreen::m_sTickPerSecond;
        unknown_158 += dt;
        float start = unknown_154;
        if (!(unknown_158 - start <= lifetime)) {
            int delay = GetEmmisionDelay();
            unknown_154 += delay * ((int)dt / delay + 1);
            int count = (int)(unknown_154 - start) / delay;
            unsigned int oldSeed = GetSeed();
            SetSeed(IncrementSeed(oldSeed, count * GetEmmisionRate()));
        }
        if (flags.active) {
            float life = GetSystemLifetime();
            if (life != 0.0f) {
                float end = startTicks + life * CScreen::m_sTickPerSecond;
                if (!(CPSManager::GetCurrentTicks() < end))
                    DeActivate();
            }
        } else if (!(CPSManager::GetCurrentTicks() <= deactivationTicks + lifetime)) {
            Terminate();
        }
        UpdateBoundingBox();
    }
}

// The command record a draw bin stores; only what Draw writes is named.
class DrawCommand {
  public:
    int sortKey;
    CStaticMesh *mesh;
    unsigned char unknown_8[4];
    void *owner;
    unsigned char unknown_10[0x1c - 0x10];
    void (*execute)(CDrawContext &, void **);
    CVector3 offset;
};
// A camera's matrix sits at +0x50 of the object the context holds.
struct DrawView {
    unsigned char unknown_0[0x50];
    CMatrix matrix;
};
static inline void SetDiff(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
}
void CParticleSystem::Draw(CDrawContext &context) {
    if (flags.unknown_31) {
        DrawCommand command;
        SetDiff(command.offset, localToWorld.GetPos(), ((DrawView *)context.sceneCamera)->matrix.GetPos());
        command.sortKey = (int)(command.offset.LengthSquared() + definition->contents->entries[49]->value.scalar);
        command.mesh = 0;
        command.execute = ExecuteDraw;
        command.owner = this;
        context.AddCommand((ERenderBins)9, command);
    }
}
