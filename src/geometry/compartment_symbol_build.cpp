// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "Compartment.h"
#include "CompartmentSymbols.h"
#include "PlacementNew.h"

extern "C" void *DWI_alloc(const char *, int, int);

typedef EAGL::Model::VariableTable::Iterator VariableIterator;
// Inferred helpers. The original keeps table->end() in memory for the comparison.
static inline bool operator==(const VariableIterator &a, const VariableIterator &b) { return a.variable == b.variable; }
static inline EAGL::Model *&ModelAt(EAGL::Model **start, int n) { return start[n]; }

void CCompartment::BuildSymbolLookup() {
    int n = models.end() - models.begin();
    if (symbols)
        delete symbols;
    void *buffer = DWI_alloc("source/compartment/compartment.cpp:3296", sizeof(CompartmentSymbols), 1024);
    symbols = new (buffer) CompartmentSymbols;
    for (int i = 0; i < n; ++i) {
        EAGL::Model::VariableTable *table = &ModelAt(models.start, i)->variableTable;
        VariableIterator it = table->find_first("MOHM");
        for (; !(it == table->end()); ++it.variable) {
            const char *name = it.variable->name;
            if (!strncmp(name, "MOHM", 4)) {
                char digits[16];
                sprintf(digits, "%d", i);
                int hash = CompartmentSymbols::Hash(digits, name);
                symbols->Insert(hash, it.variable);
            }
        }
    }
}
