// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "CompartmentInstance.h"

CCompartment::CInstanceModel::~CInstanceModel() {}

CCompartment::CInstanceModel::CInstanceModel(const CInstanceModel &other)
    : models(other.models), loaders(other.loaders) {}
