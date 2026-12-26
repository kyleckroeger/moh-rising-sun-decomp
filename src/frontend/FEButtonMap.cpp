// FEButtonMap: the buttons of a package, and which one lies in a direction. See docs/research/feng-lifecycle.md.
#include "FEButtonMap.h"
#include "FEngInterpolation.h"
#include "ShellManager.h"
#include <string.h>
#include <math.h>

// The message each direction sends; the names are recovered from the hashes.
unsigned long FEDirection_Message[8] = {
    0x72619778, // Pad_Up
    0x6fd81b16, // Pad_UpRight
    0xb5971bf1, // Pad_Right
    0xab1a49c9, // Pad_DownRight
    0x911c0a4b, // Pad_Down
    0x79891376, // Pad_DownLeft
    0x9120409e, // Pad_Left
    0x6ffb6f23  // Pad_UpLeft
};
static FEVector2 DirectionVectors[8] = {
    FEVector2(0.0f, -1.0f), FEVector2(0.70711f, -0.70711f), FEVector2(1.0f, 0.0f), FEVector2(0.70711f, 0.70711f),
    FEVector2(0.0f, 1.0f), FEVector2(-0.70711f, 0.70711f), FEVector2(-1.0f, 0.0f), FEVector2(-0.70711f, -0.70711f)
};
// The search wraps around the 640 by 480 screen: once in place, then one screen away on each side.
static FEVector2 PassOffsets[5] = {
    FEVector2(0.0f, 0.0f), FEVector2(640.0f, 0.0f), FEVector2(-640.0f, 0.0f), FEVector2(0.0f, 480.0f), FEVector2(0.0f, -480.0f)
};
static unsigned long PassWrapMode[5] = {3, 1, 1, 2, 2};

extern "C" void *DWI_alloc(const char *, int, int);

void FEButtonMap::SetCount(unsigned long newCount) {
    if (buttons) delete[] buttons;
    buttons = 0;
    if (newCount) buttons = (FEObject **)DWI_alloc("source/FEngine/FEButtonMap.cpp:40", newCount * 4, 256);
    count = newCount;
}

// Inferred inline helpers. The assignments are expanded in place, unlike FEVector2::operator=.
static inline void Zero(FEVector2 &v) { v.x = v.y = 0.0f; }
static inline FEVector2 Add(const FEVector2 &a, const FEVector2 &b) { return FEVector2(a.x + b.x, a.y + b.y); }
static inline FEVector2 Sub(const FEVector2 &a, const FEVector2 &b) { return FEVector2(a.x - b.x, a.y - b.y); }
static inline void Assign(FEVector2 &out, const FEVector2 &v) { out.x = v.x; out.y = v.y; }

FEObject *FEButtonMap::GetButtonFrom(FEObject *current, long direction, FEGameInterface *game, FEButtonWrapMode wrap) {
    FEVector2 origin, shifted, candidate;
    Zero(origin);
    Zero(shifted);
    Zero(candidate);
    float best = 1e30f;
    unsigned long winner = 0;
    ComputeButtonLocation(current, game, origin);
    for (unsigned long pass = 0; pass < 5; ++pass) {
        if (pass && !(PassWrapMode[pass] & wrap)) continue;
        Assign(shifted, Add(origin, PassOffsets[pass]));
        for (unsigned long i = 0; i < count; ++i) {
            if ((buttons[i]->flags & 0x4000000) || current == buttons[i]) continue;
            FEVector2 delta;
            Zero(delta);
            ComputeButtonLocation(buttons[i], game, candidate);
            Assign(delta, Sub(candidate, shifted));
            float distance = sqrtf(delta.Dot(delta));
            if (distance < 0.0001f) continue;
            delta *= 1.0f / distance;
            float dot = delta.Dot(DirectionVectors[direction]);
            if (!(dot < 0.0f)) dot *= dot;
            float cost;
            if (!(dot < 0.25f)) cost = (1.0f - dot) * 200.0f + distance;
            else cost = 1500.0f;
            if (!(cost >= best)) {
                winner = i;
                best = cost;
            }
        }
    }
    if (best < 1500.0f) return buttons[winner];
    return 0;
}
// Inferred inline helper.
static inline void SetXY(FEVector2 &o, const FEVector3 &v) { o.x = v.x; o.y = v.y; }
void FEButtonMap::ComputeButtonLocation(FEObject *object, FEGameInterface *game, FEVector2 &out) {
    FEMatrix4 context;
    if (!game || !object->renderContext) {
        SetXY(out, ((FEObjData *)object->data)->position);
        return;
    }
    if (!game->GetContextTransform(object->renderContext, context)) {
        SetXY(out, ((FEObjData *)object->data)->position);
        return;
    }
    FEVector3 transformed;
    transformed.x = transformed.y = transformed.z = 0;
    FEMultMatrix(&transformed, &context, &((FEObjData *)object->data)->position);
    out.x = transformed.x;
    out.y = transformed.y;
}

