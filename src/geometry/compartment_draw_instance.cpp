// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "Compartment.h"
#include "DrawContext.h"
#include "EAGLModel.h"
#include "Color.h"

class CNormColor {
  public:
    float r, g, b, a;
    CNormColor() : r(0.0f), g(0.0f), b(0.0f), a(1.0f) {}
};
namespace GlobalColorModifier {
void SetScale(const CColor &);
void SetOffset(const CNormColor &);
void SetDefaults();
} // namespace GlobalColorModifier
struct DrawInstanceData {
    unsigned char unknown00[64];
    CColor scale, offset;
};
static const char computationIndex[] __attribute__((section(".rodata.compartment_key"), aligned(4))) =
    "ComputationIndex::ComputationIndex";

// The original unit places the conversion factor between an eight-byte
// constant and the first scalar used by IsVisible.
static const float toSigned[]
    __attribute__((section(".rodata.instance_scale"), aligned(4))) = {1.0f / 127.0f};

// Set each writable occurrence, leaving other variables intact.
static inline void SetComputation(EAGL::Model &m) {
    EAGL::Model::VariableTable *table = &m.variableTable;
    EAGL::Model::VariableTable::Iterator it = table->find_first(&computationIndex[0]);
    EAGL::Model::VariableTable::Iterator end = table->find_end(&computationIndex[0]);
    for (EAGL::Model::Variable *variable = it.variable; variable != end.variable; ++variable) {
        short *data = 0;
        bool modifiable;
        if (variable->IsModifiable()) {
            data = (short *)variable->data;
            modifiable = true;
        } else {
            modifiable = false;
        }
        if (modifiable) {
            *data = 3;
        }
    }
}
void CCompartment::DrawInstance(CDrawContext &context, void **arguments) {
    EAGL::Model *model = (EAGL::Model *)arguments[1];
    const MATRIX4 *matrix = (MATRIX4 *)context.modelView;
    DrawInstanceData *instance = (DrawInstanceData *)arguments[3];
    SetComputation(*model);
    CNormColor offset;
    CNormColor *bias = &offset;
    const CColor &c = instance->offset;
    offset.r = (unsigned int)c.r * toSigned[0] - 1.0f;
    offset.g = (unsigned int)c.g * toSigned[0] - 1.0f;
    offset.b = (unsigned int)c.b * toSigned[0] - 1.0f;
    offset.a = (unsigned int)c.a * toSigned[0] - 1.0f;
    GlobalColorModifier::SetScale(instance->scale);
    GlobalColorModifier::SetOffset(*bias);
    model->Draw(*matrix);
    GlobalColorModifier::SetDefaults();
}
