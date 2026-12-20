// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#ifdef DECOMP_COMPARE
#include "Compartment.h"
#include "CompartmentSymbols.h"

template <class T>
void CCompartment::GetVariableFromSymbolLookup(T &value, const char *format,
                                               const char *suffix, int part) {
    value = 0;
    char buffer[256];
    const char *name = format;
    if (suffix) {
        sprintf(buffer, format, suffix);
        name = buffer;
    }

    char digits[16];
    sprintf(digits, "%d", part);
    int key = CompartmentSymbols::Hash(digits, name);
    void *data = 0;
    CompartmentSymbols::Iterator found = symbols->Find(key);
    for (; found != CompartmentSymbols::Iterator(); ++found) {
        EAGL::Model::Variable *var = found.entry->variable;
        if (strcmp(var->name, name) == 0) {
            data = var->IsModifiable() ? var->data : 0;
            break;
        }
    }

    if (!data) {
        EAGL::Model::VariableTable *table = &models.start[part]->variableTable;
        char fallback[256];
        if (suffix) {
            sprintf(fallback, format, suffix);
            format = fallback;
        }
        EAGL::Model::VariableTable::Iterator it = table->find_first(format);
        if (it != table->end() && it.variable->IsModifiable())
            data = it.variable->data;
    }
    value = (T)data;
}

template void CCompartment::GetVariableFromSymbolLookup(void *&, const char *, const char *, int);
#endif
