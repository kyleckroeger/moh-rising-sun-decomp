// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#ifdef DECOMP_COMPARE
#include "Compartment.h"
#include "CompartmentSymbols.h"
#include "PlacementNew.h"

extern "C" void *DWI_alloc(const char *, int, int);

void CCompartment::BuildSymbolLookup() {
    int n = models.end() - models.begin();
    delete symbols;
    void *buffer = DWI_alloc("source/compartment/compartment.cpp:3296", sizeof(CompartmentSymbols), 1024);
    symbols = new (buffer) CompartmentSymbols;
    for (int i = 0; i < n; ++i) {
        EAGL::Model::VariableTable *table = &models.start[i]->variableTable;
        EAGL::Model::VariableTable::Iterator it = table->find_first("MOHM");
        while (it != table->end()) {
            const char *name = it.variable->name;
            if (!strncmp(name, "MOHM", 4)) {
                char digits[16];
                sprintf(digits, "%d", i);
                int hash = CompartmentSymbols::Hash(digits, name);
                symbols->Insert(hash, it.variable);
            }
            ++it.variable;
        }
    }
}
#endif
