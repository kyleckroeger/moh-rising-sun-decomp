// AI-assisted typed compartment vectors for lifetime and rendering code.
// See docs/research/level-setup.md.
#ifndef COMPARTMENT_STORAGE
#define COMPARTMENT_STORAGE
#include "AnimShapeSetup.h"
#include "EAGLLoader.h"
#include "EAGLModel.h"
#include "SceneNodeFields.h"
#include "Compartment.h"
struct InstanceDef;
#include "CompartmentInstanceModel.h"
typedef char CompartmentStorageSizeCheck[sizeof(CCompartment) == 300 ? 1 : -1];
#endif
