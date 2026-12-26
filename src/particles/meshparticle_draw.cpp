// AI-assisted reconstruction of the mesh particle system's draw; see docs/ParticleRecipes.md.
#include "DrawContext.h"
#include "ParticleRecipe.h"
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
void MeshParticleSystem::Draw(CDrawContext &context) {
    if (flags.running) {
        DrawCommand command;
        CVector3 offset;
        SetDiff(offset, localToWorld.GetPos(), ((DrawView *)context.sceneCamera)->matrix.GetPos());
        command.sortKey = (int)offset.LengthSquared();
        command.secondKey = (unsigned int)definition->mesh;
        command.execute = DrawParticles;
        command.parameters[0] = this;
        context.AddCommand((ERenderBins)9, command);
    }
}
