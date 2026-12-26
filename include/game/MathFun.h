#ifndef GAME_MATHFUN_H
#define GAME_MATHFUN_H

// AI-assisted reconstruction of the original float/int template instances.
// The floating comparison also preserves the original unordered-input path.
template <class T> T MathFunClamp(T value, T min, T max) {
    if (value < min) {
        return min;
    } else {
        T result = value;
        if (!(result <= max)) {
            result = max;
        }
        return result;
    }
}

class CVector3;

// Angles, in radians.
float MathFunAtan2F(float y, float x);
void MathFunRotateAboutY(float *x, float *z, float angle);
void MathFunRotateAboutZ(float *x, float *y, float angle);
float MathFunNormalizeAngleNegativePiToPi(float angle);
float MathFunGetPanAngleDiffNoRoll(CVector3 *from, CVector3 *to, CVector3 *forward);
float MathFunGetTiltAngleDiffNoRoll(CVector3 *from, CVector3 *to, CVector3 *forward, CVector3 *up);

int MathFunCloseToZero(float value, float epsilon);

// Random numbers.
void MathFunSRandom(unsigned int seed);
unsigned int MathFunRandomUI32Raw();
int MathFunRandomSign();
int MathFunRandomSignOrZero();
long long MathFunRandomI64(long long minimum, long long maximum);
float MathFunRandomReal(float min, float max);
float MathFunRandomRealSigned(float min, float max);
long long MathFunGetRandomPercent();
int MathFunTestPercent(long long value, long long threshold);
#endif
