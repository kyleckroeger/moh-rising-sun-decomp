// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "Endian.h"

extern "C" void VMStoreAllPages();
void *TLT_LoadFromMVDBigFile(const char *, int *, bool *);

struct MotionData {
    int unknown_0;
    int rate;
    int loop;
    int hasMotion;
    MotionFrame frames[0];
};

static inline void SetKeyPosition(MotionFrame *frames, int i, const CVector3 &value) { frames[i].position = value; }
static inline CVector3 KeyPosition(const MotionFrame *frames, int key) { return frames[key].position; }
static inline CQuaternion KeyRotation(const MotionFrame *frames, int key) { return frames[key].rotation; }
static inline void SetKeyRotation(MotionFrame *frames, int key, CQuaternion rotation) {
    frames[key].rotation = rotation;
}

static inline void SetRotation(CQuaternion &rotation, float x, float y, float z, float w) {
    rotation.w = w;
    rotation.x = x;
    rotation.y = y;
    rotation.z = z;
}

static void PatchUpMVDFile(MotionData *data) {
    if (data->hasMotion) {
        CQuaternion rotation;
        SetRotation(rotation, 0.0f, 0.0f, 0.0f, 1.0f);
        CVector3 position(0.0f, 0.0f, 0.0f);
        for (int i = 0; i < data->loop; ++i) {
            position += KeyPosition(data->frames, i);
            rotation = KeyRotation(data->frames, i);
            SetKeyRotation(data->frames, i, rotation);
            data->frames[i].position = position;
        }
    }
}

static inline void SwapPosition(CVector3 &v) {
    ChangeEndian(v.x);
    ChangeEndian(v.y);
    ChangeEndian(v.z);
}

MotionData *InitMotionData(const char *file) {
    if (file && *file) {
        for (const char *p = file; *p; ++p) {
            if (*p == '\\' || *p == '/') {
                file = p + 1;
                p = file;
            }
        }
        int size = 0;
        bool loaded = false;
        MotionData *data = (MotionData *)TLT_LoadFromMVDBigFile(file, &size, &loaded);
        if (!loaded) {
            ChangeEndian(data->hasMotion);
            ChangeEndian(data->loop);
            ChangeEndian(data->rate);
            for (int i = 0; i < data->loop; ++i) {
                CVector3 position;
                CQuaternion rotation;
                position = KeyPosition(data->frames, i);
                rotation = KeyRotation(data->frames, i);
                SwapPosition(position);
                ChangeEndian(rotation.x);
                ChangeEndian(rotation.y);
                ChangeEndian(rotation.z);
                ChangeEndian(rotation.w);
                SetKeyPosition(data->frames, i, position);
                SetKeyRotation(data->frames, i, rotation);
            }
        }
        if (!loaded)
            PatchUpMVDFile(data);
        VMStoreAllPages();
        return data;
    }
    return 0;
}
