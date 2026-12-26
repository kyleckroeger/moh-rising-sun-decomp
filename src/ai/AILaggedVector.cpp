// AI-assisted reconstruction from GR8E69. The original AILaggedVector.cpp; // method names come from the symbol table, member names are inferred.
#include "AIAim.h"

void CAILaggedVector::Init(float newRate, float newLag) {
    rate = newRate;
    lag = newLag;
}

void CAILaggedVector::Reset(const CVector3 &newValue, const CVector3 &newTarget) {
    value = newValue;
    target = newTarget;
}

void CAILaggedVector::Update(const CVector3 &position, const CVector3 &, float) {
    // Opaque stack storage outside the eight-byte linkage area. Local types are unknown.
    unsigned char frameStorage[72 - 8];
    value.Set(position.x, position.y, position.z);
}
