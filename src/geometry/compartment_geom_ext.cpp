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
        VariableMap map;
        map.count = model->groupCount;
        map.used = 0;
        map.slots = 0;
        map.slots = (unsigned int **)DWI_alloc("source/compartment/compartment.cpp:1057", map.capacity(), 1024);
        g_pGeomExtMap = &map;
        int count = 0;
        InitGeomExt(root, i, model, count);
        EAGL::Model::VariableTable *table = &model->variableTable;
        EAGL::Model::Variable *end = table->variables + table->count;
        for (EAGL::Model::Variable *v = table->variables; v != end; ++v) {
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
                    number = number * 10 + (*text++ - '0');
                unsigned int *slot = g_pGeomExtMap->slots[VariableMap::index(number, side)];
                *slot = v->IsModifiable() ? (unsigned int)v->data : 0;
            }
        }
        g_pGeomExtMap = 0;
        map.count = map.used = 0;
        DWI_free(map.slots);
        map.slots = 0;
    }
}
#endif
