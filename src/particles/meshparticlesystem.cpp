// AI-assisted reconstruction of meshparticlesystem.cpp from GR8E69; see docs/ParticleRecipes.md.
#pragma implementation "MeshParticleSystem.h"
#include "profile.h"
#include <map>
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "DwiContainers.h"
#include "Sphere.h"
#include "MeshParticleSystem.h"
#include "StaticMesh.h"
#include "CQuaternion.h"
#include "DrawContext.h"
#include "CharacterSkeleton.h"
#include "EffectAttachment.h"

extern "C" float sqrtf(float);
float MathFunRandomReal(float, float);

static CQuaternion qZero(0.0f, 0.0f, 0.0f, 1.0f);
MeshParticleSystemList g_meshParticleSystemList;
// Inferred: the constructor makes one allocator fewer than a default list does, so it passes one, and an object of one
// byte would explain the four bytes between the two globals around it. The original has no symbol there, hence the local
// label, which the assembler drops.
static MeshParticleList::allocator_type g_particleAllocator __asm__(".Lg_particleAllocator");
int g_numActiveMeshParticles;

void MeshParticleSystem::Init() {
    int capacity = 0;
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    TLTResourceEntry *setting = resource->data[110];
    if ((int)setting->count > 0)
        capacity = setting->value;
    if (capacity < 10)
        capacity = 10;
    g_meshParticleSystemList.Init(capacity);
    g_numActiveMeshParticles = 0;
}

void MeshParticleSystem::DeInit() {
    MeshParticlePoolNode *next;
    for (MeshParticlePoolNode *node = g_meshParticleSystemList.active; node; node = next) {
        MeshParticleSystem *system = (MeshParticleSystem *)node->object;
        next = node->next;
        if (system->flags.running)
            system->Destroy();
    }
    g_meshParticleSystemList.Shutdown();
}

// Positive priorities may take any free system; zero requires more than two
// unused slots; negative priorities never allocate.
MeshParticleSystem *MeshParticleSystem::AllocSystem(int priority) {
    MeshParticleSystem *system = 0;
    int available = g_meshParticleSystemList.capacity - g_meshParticleSystemList.count;
    if (priority > 0 && available >= 0) {
        if (g_meshParticleSystemList.free)
            system = g_meshParticleSystemList.Pop();
    } else if (priority >= 0 && available > 2) {
        if (!g_meshParticleSystemList.free)
            system = 0;
        else
            system = g_meshParticleSystemList.Pop();
    }
    return system;
}

void MeshParticleSystem::ReleaseSystem(MeshParticleSystem *system) {
    g_meshParticleSystemList.Free(system);
}

MeshParticle *MeshParticleSystem::AllocParticle(MeshParticleList &list) {
    MeshParticle *particle = 0;
    if (g_numActiveMeshParticles < 100) {
        list.push_back(MeshParticle());
        particle = &list.back();
        g_numActiveMeshParticles++;
    }
    return particle;
}
void MeshParticleSystem::ReleaseParticle(MeshParticleList &list, MeshParticleIterator &it) {
    list.erase(it);
    g_numActiveMeshParticles--;
}

MeshParticleSystem *MeshParticleSystem::Create(CParticleDef *def) {
    int priority = def->AsMeshDef()->contents->data[1]->value;
    MeshParticleSystem *system = AllocSystem(priority);
    if (system) {
        system = new (system) MeshParticleSystem;
        system->Init(def);
    }
    return system;
}

MeshParticleSystem::MeshParticleSystem() : particles(g_particleAllocator) {
}

MeshParticleSystem::~MeshParticleSystem() {
    flags.running = 0;
}

void *MeshParticleSystem::operator new(unsigned int, void *storage) { return storage; }
void MeshParticleSystem::operator delete(void *) {}

static inline void TransformParticle(CVector3 &v, const CMatrix &m, bool translate) {
    CVector3 output;
    if (translate) {
        output.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x + m.row[3].x;
        output.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y + m.row[3].y;
        output.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z + m.row[3].z;
    } else {
        output.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
        output.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
        output.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
    }
    v = output;
}

static inline float GetZ(const CVector3 &v) { return v.z; }

static inline void SetZ(CVector3 &v, float z) { v.z = z; }

static inline void Subtract(MeshParticleColor &v, const MeshParticleColor &other) {
    v.r -= other.r;
    v.g -= other.g;
    v.b -= other.b;
    v.a -= other.a;
}

static inline void Set(MeshParticleColor &c, float r, float g, float b, float a) {
    c.r = r;
    c.g = g;
    c.b = b;
    c.a = a;
}

void MeshParticleSystem::AddParticles(float dt) {
    TLTResourceEntry **entries = definition->contents->data;
    unsigned int limit = entries[3]->value;
    float life = entries[6]->scalar;
    float lifeRange = entries[7]->scalar;
    float period = entries[8]->scalar;
    float rate = entries[9]->scalar;
    float x = entries[10]->scalar;
    float y = entries[11]->scalar;
    float z = entries[12]->scalar;
    float boxX = entries[13]->scalar;
    float boxZ = entries[15]->scalar;
    float boxY = entries[14]->scalar;
    float dx = entries[16]->scalar;
    float dy = entries[17]->scalar;
    float dz = entries[18]->scalar;
    float spread = entries[19]->scalar;
    float speed = entries[20]->scalar;
    float speedRange = entries[21]->scalar;
    float yaw = entries[26]->scalar;
    float yawRange = entries[27]->scalar;
    float pitch = entries[28]->scalar;
    float pitchRange = entries[29]->scalar;
    float roll = entries[30]->scalar;
    float rollRange = entries[31]->scalar;
    float turn = entries[32]->scalar;
    float turnRange = entries[33]->scalar;
    float tilt = entries[34]->scalar;
    float tiltRange = entries[35]->scalar;
    float spin = entries[36]->scalar;
    float spinRange = entries[37]->scalar;
    float scale = entries[38]->scalar;
    float scaleRange = entries[39]->scalar;
    float endScale = entries[40]->scalar;
    float endScaleRange = entries[41]->scalar;
    float red = entries[42]->scalar;
    float green = entries[43]->scalar;
    float blue = entries[44]->scalar;
    float alpha = entries[45]->scalar;
    float endRed = entries[46]->scalar;
    float endGreen = entries[47]->scalar;
    float endBlue = entries[48]->scalar;
    float endAlpha = entries[49]->scalar;

    CVector3 v;
    MeshParticleColor color;
    // +228 counts down to the next emission. +232 retains fractional particles.
    unknown_e4 -= dt;
    if (unknown_e4 > 0.0f)
        return;
    do {
        int count = (int)unknown_e8;
        unknown_e4 += period;
        unknown_e8 = unknown_e8 - count + rate;
        for (int i = 0; i < count; ++i) {
            MeshParticle *p = AllocParticle(particles);
            if (!p)
                break;
            float step = 1.0f / (life + MathFunRandomReal(-lifeRange, lifeRange));
            p->life = 1.0f;
            p->lifeRate = -step;

            v.x = x + MathFunRandomReal(-boxX, boxX);
            v.y = y + MathFunRandomReal(-boxY, boxY);
            SetZ(v, z + MathFunRandomReal(-boxZ, boxZ));
            TransformParticle(v, localToWorld, true);
            p->position = v;

            float sample = speed + MathFunRandomReal(-speedRange, speedRange);
            v.x = dx + MathFunRandomReal(-spread, spread);
            v.y = dy + MathFunRandomReal(-spread, spread);
            SetZ(v, dz + MathFunRandomReal(-spread, spread));
            float length = sqrtf(v.LengthSquared());
            if (length != 0.0f)
                v *= 1.0f / length;
            v *= sample;
            TransformParticle(v, localToWorld, false);
            p->velocity = v;

            v.x = yaw + MathFunRandomReal(-yawRange, yawRange);
            SetZ(v, pitch + MathFunRandomReal(-pitchRange, pitchRange));
            v.y = roll + MathFunRandomReal(-rollRange, rollRange);
            const float degreesToRadians = 0.017453294f;
            p->angles.x = v.x * degreesToRadians;
            p->angles.y = v.y * degreesToRadians;
            p->angles.z = GetZ(v) * degreesToRadians;
            v.x = turn + MathFunRandomReal(-turnRange, turnRange);
            SetZ(v, tilt + MathFunRandomReal(-tiltRange, tiltRange));
            v.y = spin + MathFunRandomReal(-spinRange, spinRange);
            p->angularVelocity.x = v.x * degreesToRadians;
            p->angularVelocity.y = v.y * degreesToRadians;
            p->angularVelocity.z = GetZ(v) * degreesToRadians;
            p->angularVelocity *= 3.0f;

            sample = scale + MathFunRandomReal(-scaleRange, scaleRange);
            p->scale = sample;
            sample = endScale + MathFunRandomReal(-endScaleRange, endScaleRange);
            p->scaleRate = (sample - p->scale) * step;
            Set(color, red, green, blue, alpha);
            p->color = color;
            Set(color, endRed, endGreen, endBlue, endAlpha);
            Subtract(color, p->color);
            color.r *= step;
            color.g *= step;
            color.b *= step;
            color.a *= step;
            p->colorRate = color;
            if (particles.size() >= limit)
                break;
        }
    } while (unknown_e4 <= 0.0f);
}

static inline void Scale(CVector3 &out, const CVector3 &v, float k) {
    out.x = v.x * k;
    out.y = v.y * k;
    out.z = v.z * k;
}

static inline void Scale(MeshParticleColor &out, const MeshParticleColor &v, float k) {
    out.r = v.r * k;
    out.g = v.g * k;
    out.b = v.b * k;
    out.a = v.a * k;
}

static inline void MeshBounds(const StaticMesh *mesh, float *center, float &radius) {
    if (mesh->part0) {
        StaticMeshPart *part = mesh->part0;
        center[0] = part->center[0];
        center[1] = part->center[1];
        center[2] = part->center[2];
        radius = part->radius;
    } else if (mesh->part1) {
        StaticMeshPart *part = mesh->part1;
        center[0] = part->center[0];
        center[1] = part->center[1];
        center[2] = part->center[2];
        radius = part->radius;
    }
}

static inline void Max(float &a, const float &b) { if (!(b <= a)) a = b; }
static inline void Min(float &a, const float &b) { if (!(b >= a)) a = b; }

void MeshParticleSystem::UpdateParticles(float dt) {
    CVector3 acceleration, previous;
    MeshParticleColor oldColor;
    CVector3 low, high;
    acceleration.Set(definition->contents->data[22]->scalar,
                     definition->contents->data[23]->scalar,
                     definition->contents->data[24]->scalar);
    acceleration *= dt;
    float drag = 1.0f - definition->contents->data[25]->scalar;
    low = localToWorld.GetPos();
    high = localToWorld.GetPos();
    MeshParticleIterator it;
    it = particles.begin();
    while (it != particles.end()) {
        MeshParticleIterator next = it;
        ++next;
        MeshParticle &p = *it;
        p.life += p.lifeRate * dt;
        previous = p.position;
        Scale(p.position, p.velocity, dt);
        p.position += previous;
        p.velocity *= drag;
        p.velocity += acceleration;
        previous = p.angles;
        Scale(p.angles, p.angularVelocity, dt);
        p.angles += previous;
        p.scale += p.scaleRate * dt;
        // The original copies the old color but stores only the scaled rate.
        oldColor = p.color;
        Scale(p.color, p.colorRate, dt);
        if (!(p.life > 0.0f)) {
            ReleaseParticle(particles, it);
        } else {
            Max(high.x, p.position.x);
            Max(high.y, p.position.y);
            Max(high.z, p.position.z);
            Min(low.x, p.position.x);
            Min(low.y, p.position.y);
            Min(low.z, p.position.z);
        }
        it = next;
    }
    CVector3 half;
    half.x = (high.x - low.x) * 0.5f;
    half.y = (high.y - low.y) * 0.5f;
    half.z = (high.z - low.z) * 0.5f;
    CVector3 midpoint(low.x + half.x, low.y + half.y, low.z + half.z);
    float size = sqrtf(half.LengthSquared());
    float scale = definition->contents->data[38]->scalar + definition->contents->data[39]->scalar;
    float meshCenter[3], meshRadius = 0.0f;
    MeshBounds(definition->mesh->mesh, meshCenter, meshRadius);
    size += meshRadius * scale * 1.2f;
    if (!(size >= 1.0f))
        size = 1.0f;
    center = midpoint;
    radius = size;
}

void MeshParticleSystem::ReleaseParticles() {
    MeshParticleIterator it;
    it = particles.begin();
    while (it != particles.end()) {
        MeshParticleIterator next = it;
        ++next;
        ReleaseParticle(particles, it);
        it = next;
    }
}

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
    CQuaternion rotation;

    context.modelView = &matrix;
    CStaticMesh *mesh = system->definition->mesh;
    // DrawMesh accepts a mesh, rendering mode, optional moving node and part number.
    void *first[4] = {mesh, (void *)3, movingNode, 0};
    void *second[4] = {mesh, (void *)3, movingNode, (void *)1};
    MeshParticleIterator it;
    for (it = system->particles.begin(); it != system->particles.end(); ++it) {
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

void MeshParticleSystem::MarkForDestruction(int mode) {
    if (flags.destroyable) {
        ISubject::MarkForDestruction(mode);
        g_scene.Remove(*this);
    }
}
void MeshParticleSystem::Destroy() {
    if (flags.destroyable) {
        ReleaseParticles();
        ReleaseSystem(this);
        delete this;
    }
}
void MeshParticleSystem::HandleEvent(ISubject *subject, ESubjectEvent event) {
    switch ((int)event) {
    case 1:
    case 2: {
        CMatrix m;
        ((ISceneNode *)subject)->GetTMLocalToWorld(m);
        SetTMLocalToWorld(m);
        break;
    }
    case 4:
    case 8:
        Detach();
        MarkForDestruction(3);
        break;
    }
}

static inline void PostMultiply(CMatrix &m, const CMatrix &o) {
    CMatrix::s_TempMat = m;
    m.Multiply(o, CMatrix::s_TempMat);
}
// Follow the attached node, advance the particles, then run down the system's lifetime.
void MeshParticleSystem::BeginUpdate(float dt) {
    float elapsed = dt * 0.016666668f;
    if (flags.running) {
        if (subject) {
            CMatrix m;
            ((ISceneNode *)subject)->GetTMLocalToWorld(m);
            if (attachMatrix)
                PostMultiply(m, *attachMatrix);
            PostMultiply(m, attachOffset);
            SetTMLocalToWorld(m);
        }
        UpdateParticles(elapsed);
        if (flags.dying) {
            deactivationTicks -= elapsed;
            if (!(deactivationTicks > 0.0f))
                Terminate();
        } else {
            if (flags.active)
                AddParticles(elapsed);
            if (!flags.eternal) {
                deactivationTicks -= elapsed;
                if (!(deactivationTicks > 0.0f))
                    DeActivate();
            }
        }
    }
}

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

int MeshParticleSystem::Attach(ISceneNode &parent, CMatrix *relative, unsigned int id) {
    EffectAttachment::Resolve(*this, parent, id);
    attachOffset.Ident();
    if (relative)
        attachOffset = *relative;
    CMatrix world;
    parent.GetTMLocalToWorld(world);
    SetTMLocalToWorld(world);
    Assign(&parent);
    g_scene.Remove(*this);
    g_scene.Add(*this, &parent);
    return 1;
}

int MeshParticleSystem::Detach() {
    Assign(0);
    attachMatrix = 0;
    return 1;
}

int MeshParticleSystem::IsVisible(CDrawContext &context) const {
    return context.IsSphereVisible(*(const COORD3 *)&center, radius);
}
unsigned int MeshParticleSystem::IsDrawEnabled() const { return 1; }
void MeshParticleSystem::SetTMLocalToWorld(const CMatrix &m) { localToWorld = m; }

void MeshParticleSystem::Init(CParticleDef *def) {
    definition = def->AsMeshDef();
    localToWorld.Ident();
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

void MeshParticleSystem::Reload() {}
void MeshParticleSystem::DeActivate() {
    flags.dying = 1;
    flags.eternal = 0;
    flags.active = 0;
    deactivationTicks = definition->contents->data[6]->scalar + definition->contents->data[7]->scalar;
}
void MeshParticleSystem::Terminate() {
    flags.running = 0;
    ReleaseParticles();
    MarkForDestruction(1);
}
