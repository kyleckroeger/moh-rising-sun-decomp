// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "Compartment.h"
#include "CompartmentSymbols.h"

// Inferred helpers. The original looks a variable up in one inlined step that leaves the value alone when it fails.
static inline EAGL::Model *&ModelAt(EAGL::Model **start, int n) { return start[n]; }
static inline void GetVariable(EAGL::Model::VariableTable *table, const char *name, void *&value) {
    void *data = 0;
    bool found;
    EAGL::Model::VariableTable::Iterator it = table->find_first(name);
    EAGL::Model::VariableTable::Iterator end = table->end();
    if (it.variable != end.variable) {
        EAGL::Model::Variable *variable = it.variable;
        if (variable->IsModifiable()) {
            data = variable->data;
            found = true;
        } else {
            found = false;
        }
        if (found)
            value = data;
    }
}
static inline void GetFormatted(EAGL::Model::VariableTable *table, void *&value, const char *format, const char *suffix) {
    char buffer[256];
    if (suffix) {
        sprintf(buffer, format, suffix);
        format = buffer;
    }
    GetVariable(table, format, value);
}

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
    CompartmentSymbols::Iterator found = symbols->Find(key);
    void *data = 0;
    for (; found != CompartmentSymbols::Iterator(); ++found) {
        EAGL::Model::Variable *var = found.entry->variable;
        if (strcmp(var->name, name) == 0) {
            data = var->IsModifiable() ? var->data : 0;
            break;
        }
    }

    if (!data)
        GetFormatted(&ModelAt(models.start, part)->variableTable, data, format, suffix);
    value = (T)data;
}

template void CCompartment::GetVariableFromSymbolLookup(void *&, const char *, const char *, int);
