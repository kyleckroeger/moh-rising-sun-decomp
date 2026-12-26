// MathFun.cpp, the whole file: angles, rotations and random numbers. See docs/MathFun.md.
// Function names come from the symbols; parameter names and return types are inferred.
#include "CRC.h"
#include "CVector3.h"
#include "MathFun.h"

extern "C" int rand();
extern "C" void srand(unsigned int seed);
extern "C" float atanf(float);
extern "C" float sinf(float);
extern "C" float cosf(float);
void iDebugMsg(const char *, ...);

bool g_bMathFunRandomSeeded = false;

// The angle convention is the game's own, and its pi lies one float above the nearest one.
float MathFunAtan2F(float y, float x) {
    if (!(x <= 0.0f))
        return atanf(-y / x);
    if (!(x >= 0.0f)) {
        if (!(y >= 0.0f))
            return 3.141593f - atanf(y / x);
        else
            return -3.141593f - atanf(y / x);
    }
    if (y <= 0.0f)
        return 1.5707965f;
    else
        return -1.5707965f;
}

void MathFunRotateAboutY(float *x, float *z, float angle) {
    float s = sinf(angle), c = cosf(angle);
    float oldX = *x;
    float oldZ = *z;
    *z = oldZ * c - oldX * s;
    *x = oldZ * s + oldX * c;
}

void MathFunRotateAboutZ(float *x, float *y, float angle) {
    float s = sinf(angle), c = cosf(angle);
    float oldX = *x;
    float oldY = *y;
    *x = oldX * c - oldY * s;
    *y = oldX * s + oldY * c;
}

// Stand-in for a function the original linker removed. Its 0 and 2 pi are still in the constants here; the name and
// the body are guesses.
static float RemovedAngleFunction(float angle) {
    if (angle < 0.0f)
        angle += 6.2831855f;
    return angle;
}

float MathFunNormalizeAngleNegativePiToPi(float angle) {
    angle -= (float)((int)(angle * (1.0f / 6.2831855f)) * 2) * 3.1415927f;
    if (!(angle <= 3.1415927f))
        angle -= 6.2831855f;
    else if (!(angle >= -3.1415927f))
        angle += 6.2831855f;
    return angle;
}

// Both angle differences change `to` in place: it becomes relative to `from`. The tilt also turns `up`.
float MathFunGetPanAngleDiffNoRoll(CVector3 *from, CVector3 *to, CVector3 *forward) {
    to->x -= from->x;
    to->y -= from->y;
    to->z -= from->z;
    float angle = MathFunAtan2F(-forward->y, forward->x);
    return MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(to->x, to->y) - angle);
}

float MathFunGetTiltAngleDiffNoRoll(CVector3 *from, CVector3 *to, CVector3 *forward, CVector3 *up) {
    float &toY = to->y;
    float heading = MathFunAtan2F(-forward->y, forward->x);
    MathFunRotateAboutZ(&up->x, &up->y, -heading);
    to->x -= from->x;
    toY -= from->y;
    to->z -= from->z;
    float angle = MathFunAtan2F(to->x, to->y);
    MathFunRotateAboutZ(&to->x, &toY, -angle);
    float current = MathFunAtan2F(-up->z, up->y);
    return MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(-to->z, to->y) - current);
}

// Stand-in, as above, for the 0.01 and -0.01.
static int RemovedToleranceFunction(float value) {
    return value < 0.01f && value > -0.01f;
}

int MathFunCloseToZero(float value, float epsilon) {
    if (value > epsilon)
        return 0;
    return value >= -epsilon;
}

void MathFunSRandom(unsigned int seed) {
    srand(seed);
    g_bMathFunRandomSeeded = true;
}

unsigned int MathFunRandomUI32Raw() {
    return rand();
}

int MathFunRandomSign() {
    return (rand() & 2) - 1;
}

int MathFunRandomSignOrZero() {
    return int(((long long)rand() * 3) >> 31) - 1;
}

long long MathFunRandomI64(long long minimum, long long maximum) {
    long long range = maximum - minimum + 1;
    return minimum + ((range * rand()) >> 31);
}

// Stand-in, as above, for three messages and the 0, 0.1 and 100 after them. The messages suggest a test that counted
// the results of the random functions.
static float RemovedRandomTest(int value, int count, float share) {
    iDebugMsg("%d - %d\n", value, count);
    iDebugMsg("-1 - %d\n", count);
    iDebugMsg(" 1 - %d\n", count);
    if (share > 0.0f)
        share += 0.1f;
    return share * 100.0f;
}

float MathFunRandomReal(float min, float max) {
    float range = max - min;
    return min + (range * (1.0f / 2147483648.0f)) * rand();
}

float MathFunRandomRealSigned(float min, float max) {
    if (min == max)
        return min;
    float range = max - min;
    float value = min + (range * (1.0f / 2147483648.0f)) * rand();
    return value * MathFunRandomSign();
}

long long MathFunGetRandomPercent() {
    return ((long long)rand() * 100) >> 31;
}

int MathFunTestPercent(long long value, long long threshold) {
    if (value < threshold)
        return 1;
    return 0;
}
