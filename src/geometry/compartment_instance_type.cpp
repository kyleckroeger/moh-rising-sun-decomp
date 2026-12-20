// A fragment of the original compartment code: instance types. Names come from the symbol table; member names
// are inferred from this code.
#include "Compartment.h"
#include "CompartmentInstanceData.h"

int CCompartment::GetInstanceType(int index) {
    return primerTable->instances->entries[index]->type;
}
