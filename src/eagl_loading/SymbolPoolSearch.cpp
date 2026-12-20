// AI-assisted reconstruction from GR8E69; see docs/Loading.md and src/eagl_loading/NOTICE.
#include "EAGLLoading.h"
namespace EAGL {
// On the 32-bit target the probe tracks a byte offset alongside its wrapping index.
static inline EAGLInternal::SymbolEntry *EntryAt(EAGLInternal::SymbolEntry **table, unsigned offset) {
    return *(EAGLInternal::SymbolEntry **)(offset + (unsigned int)table);
}

void *SymbolPool::Search(const char *Name, bool &Valid) {
    if (!mpSymbolTable) {
        Valid = false;
        return 0;
    }
    unsigned index = HashFunction(Name);
    unsigned count = 0;
    unsigned offset = index * sizeof(*mpSymbolTable);
    EAGLInternal::SymbolEntry *found, *pSymbol;
    while (!(pSymbol = EntryAt(mpSymbolTable, offset)) ||
           strcmp(Name, (char *)(pSymbol + 1)) != 0 ||
           !(found = EntryAt(mpSymbolTable, offset))) {
        if (count > mTableLength)
            goto end;
        index++;
        offset += sizeof(*mpSymbolTable);
        if (index >= mTableLength)
            index = offset = 0;
        count++;
    }
    Valid = true;
    return found->Address;
end:
    Valid = false;
    return 0;
}
} // namespace EAGL
