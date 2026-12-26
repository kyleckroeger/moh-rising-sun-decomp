// AI-assisted reconstruction from GR8E69. See docs/ParticleRecipes.md.
#include "profile.h"
#include "MeshParticle.h"
#include "StartupStorage.h"

// Inlined STLport _List_base initialization. The sentinel occupies a full node.
static inline void InitParticleList(MeshParticleList *list) {
    typedef _STL::_List_node<MeshParticle> Node;
    typedef _STL::allocator<Node> NodeAllocator;
    typedef _STL::_STLP_alloc_proxy<Node *, Node, NodeAllocator> Proxy;
    new (StartupStorage(list->_M_node)) Proxy(NodeAllocator(), (Node *)0);
    Node *head = list->_M_node.allocate(1);
    head->_M_next = head;
    head->_M_prev = head;
    list->_M_node._M_data = head;
}

MeshParticleSystem::MeshParticleSystem() {
    // Each member matrix checks class initialization during construction.
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    centerW = 1.0f;
    InitParticleList((MeshParticleList *)particles);
}

MeshParticleSystem::~MeshParticleSystem() {
    flags.running = 0;
    Particles().~MeshParticleList();
}

void *MeshParticleSystem::operator new(unsigned int, void *storage) { return storage; }
void MeshParticleSystem::operator delete(void *) {}

extern "C" float sqrtf(float);
float MathFunRandomReal(float, float);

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
            MeshParticle *p = AllocParticle(Particles());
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
            if (Particles().size() >= limit)
                break;
        }
    } while (unknown_e4 <= 0.0f);
}
