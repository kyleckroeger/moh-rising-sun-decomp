// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#ifdef DECOMP_COMPARE
#include "Compartment.h"
#include "CompartmentGeometry.h"
#include "EAGLModel.h"
#include <ctype.h>

extern "C" void *DWI_alloc(const char *, int, int);

void CCompartment::InitGeomExt(PartitionNode *root) {
    int total = models.end() - models.begin();
    for (int i = 0; i < total; ++i) {
        EAGL::Model *model = models.start[i];
        VariableMap map(model->groupCount);
        VariableMap &m = map;
        m.slots = (unsigned int **)DWI_alloc("source/compartment/compartment.cpp:1057", m.capacity(), 1024);
        g_pGeomExtMap = &map;
        int count = 0;
        InitGeomExt(root, i, model, count);
        EAGL::Model::Variable *v = model->variableTable.variables;
        EAGL::Model::Variable *end = v + model->variableTable.count;
        for (; v != end; ++v) {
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
#endif
