// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Motion handling follows StaticObjectTranslate.cpp.
#include "SceneObjects.h"
extern "C" float sqrtf(float);

// A motion's header, followed by its key frames; names descriptive.
struct MotionData {
    int unknown_0;
    int rate;
    int loop;
    int hasMotion;
    MotionFrame frames[0];
};

static inline void SetSub(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
}

static inline CVector3 KeyPosition(const MotionFrame *frames, int i) { return frames[i].position; }

void CHierObject::ModifyMotionData(MotionData *data) {
    if (data) {
        int frameCount = data->loop;
        motionLoop = frameCount;
        motionRate = (float)data->rate;
        bool hasMotion = true;
        if (!data->hasMotion)
            hasMotion = false;
        flags.hasMotion = hasMotion;
        MotionFrame *frames = data->frames;
        motionFrames = frames;
        motionTimer = 0;
        motionKey = 0;
        if (dumpAge != 0.0f) {
            int last;
            if (frameCount <= 8)
                last = frameCount - 1;
            else
                last = 9;
            CVector3 start = KeyPosition(frames, 0);
            CVector3 end = KeyPosition(frames, last);
            CVector3 delta;
            SetSub(delta, end, start);
            float length = sqrtf(delta.LengthSquared());
            motionRate *= length * (60.0f / (motionRate * (float)(last + 1))) / dumpAge;
        }
    } else {
        motionFrameCount = 0;
        motionSpeed = 0;
        motionLoop = 0;
        motionRate = 0.0f;
        flags.hasMotion = 0;
        motionFrames = 0;
    }
}

void CHierObject::RegisterBulletDamage(int index, int minClass, int maxClass, float multiplier) {
    if (index > 0) {
        ((CHierObject *)GetSubObject(index))->RegisterBulletDamage(0, minClass, maxClass, multiplier);
        return;
    }
    for (int i = 0; i <= 1; i++) {
        int used = bulletDamage[i].minClass != -1;
        if (!used) {
            bulletDamage[i].minClass = minClass;
            bulletDamage[i].maxClass = maxClass;
            bulletDamage[i].multiplier = multiplier;
            return;
        }
    }
}

float CHierObject::GetBulletDamageMultiplierByClass(int index, int bulletClass) {
    if (index > 0)
        return ((CHierObject *)GetSubObject(index))->GetBulletDamageMultiplierByClass(0, bulletClass);
    for (int i = 0; i <= 1; i++) {
        if (bulletClass >= bulletDamage[i].minClass && bulletClass <= bulletDamage[i].maxClass)
            return bulletDamage[i].multiplier;
    }
    return 0.0f;
}
