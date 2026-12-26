// AI-assisted reconstruction from GR8E69. The whole file; see docs/Loading.md and NOTICE.
#include "EAGLLoading.h"

// Adapted from dbalatoni13/nfsmw 1f2cdd7996791c81a580b3f7b36b44d4f9f6719c, CC0.
namespace EAGL {
void SymbolPool::Insert(const char *Name, void *value) {
    unsigned int i;

    if (!mpSymbolTable) {
        mTableLength = EAGL::INIT_TABLE_SIZE;
        mpSymbolTable = reinterpret_cast<EAGLInternal::SymbolEntry **>(EAGLInternal::EAGLMalloc(
            EAGL::INIT_TABLE_SIZE * sizeof(*mpSymbolTable), "EAGL::SymbolPool::mpSymbolTable"));
        for (i = 0; i < mTableLength; i++) {
            mpSymbolTable[i] = 0;
        };
    }

    unsigned int index = HashFunction(Name);

    while (mpSymbolTable[index]) {
        index++;
        if (index >= mTableLength) {
            index = 0;
        }
    }
    mpSymbolTable[index] = reinterpret_cast<EAGLInternal::SymbolEntry *>(value);
    mTableSize++;
    if (mTableSize >= mTableLength) {
        const int oldTableLength = mTableLength;
        EAGLInternal::SymbolEntry **oldTable = mpSymbolTable;
        mTableLength = oldTableLength * 2;

        mpSymbolTable = reinterpret_cast<EAGLInternal::SymbolEntry **>(EAGLInternal::EAGLMalloc(
            mTableLength * sizeof(*mpSymbolTable), "EAGL::SymbolPool::mpSymbolTable"));

        for (i = 0; i < mTableLength; i++) {
            mpSymbolTable[i] = 0;
        }

        mTableSize = 0;
        for (int i = 0; i < oldTableLength; i++) {
            Insert(reinterpret_cast<const char *>(oldTable[i] + 1), oldTable[i]);
        }

        if (oldTable) {
            EAGLInternal::EAGLFree(oldTable, oldTableLength * sizeof(*oldTable));
        }
    }
}

void SymbolPool::RemoveSymbol(const char *Name) {
    if (!mpSymbolTable)
        return;
    unsigned int index = HashFunction(Name), count = 0;
    EAGLInternal::SymbolEntry *p;
    while (!(p = mpSymbolTable[index]) || strcmp(Name, (char *)(p + 1)) != 0) {
        if (count > mTableLength)
            return;
        index++;
        if (index >= mTableLength)
            index = 0;
        count++;
    }
    EAGLInternal::SymbolEntry *entry = mpSymbolTable[index];
    if (entry) {
        EAGLInternal::EAGLFree(entry, strlen((char *)(entry + 1)) + sizeof(*entry) + 1);
        mpSymbolTable[index] = 0;
        mTableSize--;
    }
}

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

SymbolPool::SymbolPool() {
    mTableLength = INIT_TABLE_SIZE;
    mTableSize = 0;
    mpSymbolTable = 0;
    mpFunctions = 0;
}
void SymbolPool::FreeMemory() {
    Empty();
    if (mpSymbolTable) {
        EAGLInternal::EAGLFree(mpSymbolTable, mTableLength * sizeof(*mpSymbolTable));
        mpSymbolTable = 0;
    }
}
SymbolPool::~SymbolPool() {
    Empty();
    if (mpSymbolTable) {
        EAGLInternal::EAGLFree(mpSymbolTable, mTableLength * sizeof(*mpSymbolTable));
        mpSymbolTable = 0;
    }
}
const char *SymbolPool::AddSymbol(const char *Name, void *Address) {
    EAGLInternal::SymbolEntry *p = (EAGLInternal::SymbolEntry *)EAGLInternal::EAGLMalloc(
        strlen(Name) + sizeof(*p) + 1, "EAGL::SymbolEntry");
    p->Address = Address;
    strcpy((char *)(p + 1), Name);
    Insert(Name, p);
    return (char *)(p + 1);
}
void SymbolPool::Empty() {
    if (mpSymbolTable) {
        for (unsigned int i = 0; i < mTableLength; i++) {
            EAGLInternal::SymbolEntry *p = mpSymbolTable[i];
            if (p)
                EAGLInternal::EAGLFree(p, strlen((char *)(p + 1)) + sizeof(*p) + 1);
            mpSymbolTable[i] = 0;
        }
    }
    mTableSize = 0;
    while (mpFunctions) {
        EAGLInternal::FunctionEntry *p = mpFunctions;
        mpFunctions = p->Next;
        EAGLInternal::EAGLFree(p, sizeof(*p));
    }
    mpFunctions = 0;
}
} // namespace EAGL
