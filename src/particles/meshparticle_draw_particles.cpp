// AI-assisted partial GR8E69 reconstruction. See docs/ParticleRecipes.md.
#ifdef DECOMP_COMPARE
#include "profile.h"
#include "MeshParticle.h"
#include "StaticMesh.h"
#include "CQuaternion.h"

static inline void Scale(CMatrixRow &row, float scale) {
    row.x *= scale;
    row.y *= scale;
    row.z *= scale;
}
void MeshParticleSystem::DrawParticles(CDrawContext &context, void **parameters) {
    MeshParticleSystem *system = (MeshParticleSystem *)parameters[0];
    CMatrix *saved = context.modelView;
    CheckedMatrix matrix;
    CQuaternion rotation;
    CMatrix *transform = &matrix;

    context.modelView = transform;
    CStaticMesh *mesh = system->definition->mesh;
    // DrawMesh accepts a mesh, rendering mode, optional moving node and part number.
    void *first[4];
    void *second[4];
    first[0] = mesh;
    first[1] = (void *)3;
    first[2] = 0;
    first[3] = 0;
    second[0] = mesh;
    second[1] = (void *)3;
    second[2] = 0;
    second[3] = (void *)1;

    MeshParticleIterator it;
    for (it = system->Particles().begin(); it != system->Particles().end(); ++it) {
        MeshParticle *particle = &*it;
        rotation.SetFromEuler(particle->angles.x, particle->angles.y, particle->angles.z);
        rotation.GetMatrix(matrix);
        float scale = particle->scale;
        Scale(transform->row[0], scale);
        Scale(transform->row[1], scale);
        Scale(transform->row[2], scale);
        Scale(transform->row[3], scale);
        transform->SetPos(particle->position);
        if (mesh->mesh->part0) {
            CStaticMesh::DrawMesh(context, first);
        }
        if (mesh->mesh->part1) {
            CStaticMesh::DrawMesh(context, second);
        }
    }
    context.modelView = saved;
}

#endif
