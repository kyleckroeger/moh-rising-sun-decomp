// AI-assisted reconstruction of the mesh particle system's setup from its definition; see docs/ParticleRecipes.md.
#include "ParticleRecipe.h"
float MathFunRandomReal(float, float);
void MeshParticleSystem::Init(CParticleDef *def) {
    definition = def->AsMeshDef();
    localToWorld.GetSlot(0);
    flags.eternal = 0;
    flags.active = 1;
    flags.dying = 0;
    flags.running = 1;
    unknown_e4 = 0.0f;
    unknown_e8 = definition->contents->data[9]->scalar;
    radius = 1.0f;
    flags.destroyable = 1;
    float variance = definition->contents->data[5]->scalar;
    deactivationTicks = definition->contents->data[4]->scalar;
    deactivationTicks += MathFunRandomReal(-variance, variance);
    if (definition->contents->data[4]->scalar == 0.0f)
        flags.eternal = 1;
    else
        flags.eternal = 0;
    Reload();
}
