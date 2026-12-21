// AI-assisted reconstruction from GR8E69. Fragments of the original AILaggedVector.cpp;
// method names come from the symbol table, member names are inferred.
#include "AIAim.h"

void CAILaggedVector::Init(float newRate, float newLag) {
    rate = newRate;
    lag = newLag;
}

void CAILaggedVector::Reset(const CVector3 &newValue, const CVector3 &newTarget) {
    value = newValue;
    target = newTarget;
}
