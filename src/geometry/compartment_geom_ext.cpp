// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "Compartment.h"
#include "CompartmentGeometry.h"
#include "EAGLModel.h"
#include <ctype.h>

extern "C" void *DWI_alloc(const char *, int, int);

// Inferred: same accessor as in compartment_symbol_build.cpp.
static inline EAGL::Model *&ModelAt(EAGL::Model **start, int n) { return start[n]; }

void CCompartment::InitGeomExt(PartitionNode *root) {
    int total = models.end() - models.begin();
    for (int i = 0; i < total; ++i) {
        EAGL::Model *model = ModelAt(models.start, i);
        VariableMap map(model->groupCount);
        VariableMap &m = map;
        m.slots = (unsigned int **)DWI_alloc("source/compartment/compartment.cpp:1057", m.capacity(), 1024);
        g_pGeomExtMap = &map;
        int count = 0;
        InitGeomExt(root, i, model, count);
        EAGL::Model::VariableTable::Iterator it(model->variableTable.variables);
        EAGL::Model::VariableTable::Iterator end = model->variableTable.end();
        for (; it.variable != end.variable; ++it.variable) {
            EAGL::Model::Variable *v = it.variable;
            const char *text = v->name;
            int side;
            switch (*text) {
            case 'I':
                side = 0;
                text += 7;
                break;
            case 'C':
                side = 1;
                text += 19;
                break;
            default:
                side = -1;
            }
            if (side != -1) {
                int number = 0;
                while (isdigit(*text))
                {
                    number *= 10;
                    number += *text++ - '0';
                }
                unsigned int *slot = g_pGeomExtMap->slot(number, side);
                if (v->IsModifiable())
                    *slot = (unsigned int)v->data;
                else
                    *slot = 0;
            }
        }
        g_pGeomExtMap = 0;
    }
}
