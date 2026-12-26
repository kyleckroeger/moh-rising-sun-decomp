// AI-assisted reconstruction of anim_texture.cpp from GR8E69: animated textures, their frames and the CRCs the
// scripts name them by. See docs/research/broad-source-sweep.md and docs/research/level-setup.md.
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "profile.h"
#include <map>
#include <vector>
#include <algorithm>
#include <string.h>
#include "CRC.h"
#include "TARExtension.h"
#include "ShapeFile.h"
#include "AnimShape.h"

template <class T> T MathFunClamp(T, T, T);

_STL::map<int, AnimShape::InitParams> AnimShape::ms_initMap;

void AnimShape::Decompress(int index) {
    char *base = reinterpret_cast<char *>(shapeFile);
    pendingShape = reinterpret_cast<SHAPE *>(base + *reinterpret_cast<unsigned int *>(base + 20 + index * 8));
    dirty = 1;
}

static void encodeName(char *out, int value) {
    char alphabet[] = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ~!";
    out[0] = alphabet[value & 63];
    out[1] = alphabet[(value >> 6) & 63];
    out[2] = alphabet[(value >> 12) & 63];
    out[3] = alphabet[(value >> 18) & 63];
    out[4] = 0;
}
static int HexStrToInt(const char *text) {
    int value = 0;
    while (*text) {
        int c = (signed char)*text;
        value <<= 4;
        if (c >= '0' && c <= '9')
            value += c - '0';
        else if (c >= 'a' && c <= 'f')
            value += c - 'a' + 10;
        else if (c >= 'A' && c <= 'F')
            value += c - 'A' + 10;
        ++text;
    }
    return value;
}
AnimShape *AnimShape::FindFromCRC(int crc) {
    char encoded[5];
    AnimShape *shape = ms_pShapes;
    encodeName(encoded, crc);
    while (shape && strncmp(encoded, shape->name, 5))
        shape = shape->next;
    return shape;
}

static inline void ApplySettings(AnimShape *shape, AnimShape::EState mode, float rate) {
    shape->state = mode;
    shape->frameRate = rate;
    shape->frame = -1.0f;
    shape->updateFrame = -1;
}

void AnimShape::InitByCRC(int key, EState mode, float rate) {
    AnimShape *shape = FindFromCRC(key);
    if (shape) {
        ApplySettings(shape, mode, rate);
    }
    InitParams settings;
    settings.state = mode;
    settings.frameRate = rate;
    ms_initMap[key] = settings;
}

void AnimShape::SetStateByCRC(int crc, EState state) {
    AnimShape *shape = FindFromCRC(crc);
    if (shape)
        shape->state = state;
}
void AnimShape::SetFrameByCRC(int crc, float frame) {
    AnimShape *shape = FindFromCRC(crc);
    if (shape)
        shape->SetFrame(frame);
}
void AnimShape::SetFrameRateByCRC(int crc, float rate) {
    AnimShape *shape = FindFromCRC(crc);
    if (shape)
        shape->frameRate = rate;
}

void AnimShape::ResetByCRC(int crc) {
    for (AnimShape *shape = ms_pShapes; shape; shape = shape->next) {
        if (shape->crc == crc) {
            shape->frame = -1.0f;
            shape->updateFrame = -1;
        }
    }
}

void AnimShape::AdvanceByCRC(int crc) {
    AnimShape *shape = FindFromCRC(crc);
    if (shape)
        shape->StepToNextFrame();
}
void AnimShape::AddToGlobalList() {
    next = ms_pShapes;
    ms_pShapes = this;
}
void AnimShape::RemoveFromGlobalList() {
    AnimShape **link = &ms_pShapes;
    while (*link && *link != this)
        link = &(*link)->next;
    if (*link) {
        *link = next;
        next = 0;
    }
}

AnimShape::AnimShape(ShapeFile &file) {
    Init(file);
    AddToGlobalList();
}

AnimShape::AnimShape(const AnimShape &other) {
    *this = other;
    AddToGlobalList();
}

void AnimShape::Init(ShapeFile &file) {
    shapeFile = &file;
    SHAPE_name(&file, 0, name);
    name[4] = 0;
    crc = HexStrToInt(name);
    frameCount = shapeFile->count;
    _STL::map<int, InitParams>::iterator info = ms_initMap.find(crc);
    if (info != ms_initMap.end()) {
        const InitParams &settings = info->second;
        int mode = settings.state;
        state = mode;
        frameRate = settings.frameRate;
    } else {
        state = 'L';
        frameRate = 30.0f;
    }
    updateFrame = -1;
    frame = -1.0f;
    SHAPE *first = shapeFile->Shape(0);
    compressed = (*(unsigned char *)first >> 7);
    dirty = 0;
    if (compressed) {
        // The two trailing entries are swap buffers, not animation frames.
        frameCount -= 2;
        boundShape = shapeFile->Shape(frameCount);
        pendingShape = shapeFile->Shape(frameCount + 1);
        SHAPE_depth(first);
        SHAPE_size(boundShape);
        SHAPE_size(pendingShape);
    } else {
        pendingShape = boundShape = 0;
    }
}

AnimShape::~AnimShape() {
    RemoveFromGlobalList();
    if (compressed) {
        if (boundShape)
            boundShape = 0;
        if (pendingShape)
            pendingShape = 0;
    }
}

AnimShape &AnimShape::operator=(const AnimShape &other) {
    if (&other != this) {
        memcpy(name, other.name, 5);
        state = other.state;
        compressed = other.compressed;
        dirty = other.dirty;
        crc = other.crc;
        updateFrame = other.updateFrame;
        frameCount = other.frameCount;
        frameRate = other.frameRate;
        frame = other.frame;
        boundShape = other.boundShape;
        pendingShape = other.pendingShape;
        shapeFile = other.shapeFile;
        tars = other.tars;
        ((AnimShape &)other).boundShape = 0;
        ((AnimShape &)other).pendingShape = 0;
    }
    return *this;
}

void AnimShape::Update(float elapsed) { AdvanceFrames(elapsed * frameRate * 0.016683351248502731f); }

void AnimShape::AdvanceFrames(float amount) {
    float value = frame;
    switch ((signed char)state) {
    case StateL:
    case StateO:
    case StateP:
        value += amount;
        if (!(value >= 0.0f))
            value = 0.0f;
        break;
    case Statel:
    case Stateo:
    case Statep:
        value -= amount;
        if (!(value < (float)frameCount))
            value = (float)frameCount - 1.0f;
        break;
    }
    while (value < 0.0f || value >= (float)frameCount) {
        switch ((signed char)state) {
        case StateO:
            if (!(value < (float)frameCount)) {
                value = (float)frameCount - 1.0f;
                state = StateDefault;
            }
            break;
        case Stateo:
            if (!(value >= 0.0f)) {
                value = 0.0f;
                state = StateDefault;
            }
            break;
        case StateL:
            if (!(value < (float)frameCount))
                value -= (float)frameCount;
            break;
        case Statel:
            if (!(value >= 0.0f))
                value += (float)frameCount;
            break;
        case StateP:
            if (!(value < (float)frameCount)) {
                value = (float)frameCount - (value - (float)frameCount) - 1.0f;
                state = Statep;
            }
            break;
        case Statep:
            if (!(value >= 0.0f)) {
                value = -value;
                state = StateP;
            }
            break;
        case StateDefault:
        default:
            value = MathFunClamp(value, 0.0f, (float)frameCount - 1.0f);
            break;
        }
    }
    if ((int)value != (int)frame)
        Decompress((int)value);
    frame = value;
}

void AnimShape::SetFrame(float value) {
    if (!(value >= 0.0))
        value = 0.0f;
    if (!(value <= (float)frameCount))
        value = (float)frameCount;
    if (value != frame)
        Decompress((int)value);
    frame = value;
}

void AnimShape::StepToNextFrame() { AdvanceFrames(1.0f); }

// Stand-in. Proven: the original's constant pool ends with a -1.0f after the 1.0f above, and no surviving function
// uses it, so the linker removed something here. Guessed: its name, and that it was the reverse of the function above.
// A dropped copy of IVolume::GetRadius, which returns -1.0f, is no simpler: the compiler only emits one in a file that
// uses a volume, and nothing that survives here does.
void AnimShape::StepToPreviousFrame() { AdvanceFrames(-1.0f); }

void AnimShape::RebindTARs() {
    if (dirty) {
        SHAPE *old = boundShape;
        boundShape = pendingShape;
        pendingShape = old;
        dirty = 0;
        for (_STL::vector<EAGL::TAR *>::iterator it = tars.begin(); it != tars.end(); ++it)
            (*it)->SwapShape(boundShape);
    }
}

void AnimShape::RegisterTAR(EAGL::TAR &tar) {
    tars.push_back(&tar);
}

void AnimShape::UnRegisterTAR(EAGL::TAR &tar) {
    EAGL::TAR **it = _STL::find(tars.begin(), tars.end(), &tar);
    if (it != tars.end())
        tars.erase(it);
}
