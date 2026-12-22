// AI-assisted partial GR8E69 reconstruction. See docs/ParticleRecipes.md.
#include "profile.h"
#include "MeshParticle.h"
#include "StaticMesh.h"
#include "CQuaternion.h"

typedef _STL::_List_node<MeshParticle> ParticleNode;

static inline void ScaleRows(CMatrix &m, float scale) {
    m.row[0].x *= scale;
    m.row[0].y *= scale;
    m.row[0].z *= scale;
    m.row[1].x *= scale;
    m.row[1].y *= scale;
    m.row[1].z *= scale;
    m.row[2].x *= scale;
    m.row[2].y *= scale;
    m.row[2].z *= scale;
    m.row[3].x *= scale;
    m.row[3].y *= scale;
    m.row[3].z *= scale;
}

void MeshParticleSystem::DrawParticles(CDrawContext &context, void **parameters) {
    MeshParticleSystem *system = (MeshParticleSystem *)parameters[0];
    CMatrix *saved = context.modelView;
    void *movingNode = 0;
    CMatrix matrix;
    CMatrix *transform = &matrix;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    CQuaternion rotation;

    context.modelView = transform;
    CStaticMesh *mesh = system->definition->mesh;
    // DrawMesh accepts a mesh, rendering mode, optional moving node and part number.
    void *first[4] = {mesh, (void *)3, movingNode, 0};
    void *second[4] = {mesh, (void *)3, movingNode, (void *)1};
    MeshParticleIterator it;
    for (it = system->Particles().begin(); it != system->Particles().end(); ++it) {
        ParticleNode *entry = (ParticleNode *)it._M_node;
        MeshParticle *particle = &entry->_M_data;
        rotation.SetFromEuler(entry->_M_data.angles.x, entry->_M_data.angles.y, entry->_M_data.angles.z);
        rotation.GetMatrix(matrix);
        ScaleRows(matrix, particle->scale);
        matrix.SetPos(particle->position);
        if (mesh->mesh->part0) {
            CStaticMesh::DrawMesh(context, first);
        }
        if (mesh->mesh->part1) {
            CStaticMesh::DrawMesh(context, second);
        }
    }
    context.modelView = saved;
}
