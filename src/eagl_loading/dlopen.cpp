// AI-assisted reconstruction of EAGL's dlopen.cpp from GR8E69, adapted from the CC0 nfsmw reference named in NOTICE.
// See docs/Loading.md and docs/research/loader-resolution.md.
#pragma implementation "EAGLDynamicLoader.h"
#include "EAGLDynamicLoader.h"

static void *dlsym(void *handle, const char *name);

namespace EAGL {
const char DynamicLoader::ModelType[] = "Model";
// The five Unknown constants are in the original between and behind the types that other code uses. Nothing uses them,
// so the linker kept their bytes but no names.
extern const char Unknown1[] = "";
extern const char Unknown2[] = "R";
const char DynamicLoader::ShapeType[] = "SHAPE";
const char DynamicLoader::AnimBankType[] = "AnimationBank";
const char DynamicLoader::BoneType[] = "Bone";
const char DynamicLoader::SkeletonType[] = "Skeleton";
extern const char Unknown3[] = "h";
extern const char Unknown4[] = "";
extern const char Unknown5[] = "Id";

SymbolPool DynamicLoader::gSymbolPool;
ConstructorPool DynamicLoader::gConsPool;
RuntimeAllocConstructorPool DynamicLoader::gRuntimeAllocConsPool;
static HashPointer *hashhead = 0;
} // namespace EAGL

static const char gRuntimeAllocType[] = "RUNTIME_ALLOC::";

namespace EAGL {
void DynamicLoader::RunConstructors() {
    int n = GetCount();
    int N = 0;

    for (int i = 0; i < n; i++) {
        Symbol s = GetSymbol(i);
        if (s.isInternalRef) {
            Constructor c = gConsPool.FindConstructor(s.type);
            if (c) {
                N++;
            }
        }
    }
    if (N > 0) {
        destructors = reinterpret_cast<DestructorEntry *>(
            EAGLInternal::EAGLMalloc(N * sizeof(*destructors), "EAGL::dynamic destructor list"));
        N = 0;
        for (int i = 0; i < n; i++) {
            Symbol s = GetSymbol(i);
            if (s.isInternalRef) {
                Constructor c = gConsPool.FindConstructor(s.type);
                if (!c) {
                    continue;
                }
                Destructor d = gConsPool.FindDestructor(s.type);
                c(s.data, this, s.name);
                destructors[N].d = d;
                destructors[N].data = s.data;
                N++;
            }
        }
    }
    nDestructors = N;
}

static inline unsigned short Swap16(unsigned short v) { return (v << 8) | (v >> 8); }
static inline unsigned Swap32(unsigned v) {
    return Swap16(v >> 16) | (unsigned)Swap16(v & 65535) << 16;
}

// Inferred: the entry's initialization in one step, from values already read.
static inline void InitEntry(RuntimeAllocDestructorEntry *entry, RuntimeAllocDestructor destroy, void *data, int auxData) {
    entry->d = destroy;
    entry->data = data;
    entry->auxData = auxData;
    entry->next = 0;
}

void DynamicLoader::Resolve() {
    HashPointer *h = (HashPointer *)handle;
    if (!h || h->resolved)
        return;

    h->resolved = true;
    ELFHeader *e = h->e;
    ELFSectionHeader *sections = h->sections;
    bool failed = false;
    const char *missing[32];
    int missingCount = 0;

    for (int i = 0; i < e->e_shnum; ++i) {
        if (sections[i].sh_type != 9) // SHT_REL
            continue;
        int count = (int)sections[i].sh_size / (int)sizeof(ELF32_Rel);
        char *base = (char *)sections[i].sh_vinfo;
        ELF32_Rel *rel = (ELF32_Rel *)sections[i].sh_voffset;
        ELF32_Sym *symbols = (ELF32_Sym *)sections[i].sh_vlink;
        while (count--) {
            rel->r_offset = Swap32(rel->r_offset);
            rel->r_info = Swap32(rel->r_info);
            unsigned value = 0;
            ELF32_Sym *s = &symbols[rel->r_info >> 8];
            // External results are cached as offsets from section 1. Retry the
            // same symbol after each successful lookup to use the normal path.
        retry:
            switch (s->st_info & 15) {
            case 0:
            case 1:
            case 2:
            case 3: {
                int index = s->st_shndx;
                if (index > 0 && index < e->e_shnum) {
                    value = sections[index].sh_offset;
                } else {
                    for (HashPointer *other = hashhead; other; other = other->next) {
                        if (other == h)
                            continue;
                        void *address = dlsym(other, h->strtab + s->st_name);
                        if (address) {
                            s->st_shndx = 1;
                            s->st_value = (unsigned)address - sections[s->st_shndx].sh_offset;
                            s->st_other = 2;
                            goto retry;
                        }
                    }
                    if (h->pSearchFunction) {
                        bool found;
                        void *address = h->pSearchFunction(h->strtab + s->st_name, found);
                        if (found) {
                            s->st_shndx = 1;
                            s->st_value = (unsigned)address - sections[s->st_shndx].sh_offset;
                            s->st_other = 3;
                            goto retry;
                        }
                    }
                    bool registered;
                    void *address = gSymbolPool.Search(h->strtab + s->st_name, registered);
                    if (registered) {
                        s->st_shndx = 1;
                        s->st_value = (unsigned)address - sections[s->st_shndx].sh_offset;
                        s->st_other = 4;
                        goto retry;
                    }

                    Symbol symbol;
                    symbol.name = h->strtab + s->st_name;
                    symbol.type = h->strtab + s->st_name + strlen(symbol.name) + 1;
                    if (*symbol.type == 127)
                        ++symbol.type;
                    else
                        --symbol.type;
                    if (!strncmp(gRuntimeAllocType, symbol.name, strlen(gRuntimeAllocType))) {
                        const char *name = symbol.name + strlen(gRuntimeAllocType);
                        RuntimeAllocConstructor create = gRuntimeAllocConsPool.FindConstructor(symbol.type);
                        if (create) {
                            RuntimeAllocDestructor destroy = gRuntimeAllocConsPool.FindDestructor(symbol.type);
                            int auxData;
                            bool owned = false;
                            symbol.data = create(name, this, auxData, owned, symbol.name);
                            if (owned && symbol.data) {
                                RuntimeAllocDestructorEntry *entry = (RuntimeAllocDestructorEntry *)
                                    EAGLInternal::EAGLMalloc(sizeof(RuntimeAllocDestructorEntry), 0);
                                InitEntry(entry, destroy, symbol.data, auxData);
                                entry->next = RuntimeAllocDestructors;
                                RuntimeAllocDestructors = entry;
                            }
                            s->st_shndx = 1;
                            s->st_value = (unsigned)symbol.data - sections[s->st_shndx].sh_offset;
                            s->st_other = 5;
                            goto retry;
                        }
                    }

                    if (!failed) {
                        failed = true;
                        PrintMessage(0, "\n------------------------------------\n");
                        PrintMessage(0, "ERROR: DynamicLoader::Resolve - Failed to resolve the following undefined\n"
                                        "relocation symbol(s):\n\n");
                    }
                    if (missingCount < 32) {
                        bool seen = false;
                        for (int j = 0; j < missingCount; ++j) {
                            if (h->strtab + s->st_name == missing[j]) {
                                seen = true;
                                break;
                            }
                        }
                        if (!seen) {
                            missing[missingCount++] = h->strtab + s->st_name;
                            PrintMessage(0, "   %s\n", h->strtab + s->st_name);
                        }
                    }
                }
                value += s->st_value;
                break;
            }
            default:
                PrintMessage(0, "dlopen: Relocation to a symbol type I don't understand! (symbol %s type %d)\n",
                             h->strtab + s->st_name, s->st_info & 15);
                break;
            }

            // These are the input file's MIPS relocation numbers, including the
            // jump field. Even unhandled types swap the destination word.
            unsigned *word = (unsigned *)(base + rel->r_offset);
            *word = Swap32(*word);
            switch ((int)(rel->r_info & 255)) {
            case 0:
            case 1:
            case 3:
                break;
            case 2:
                *word += value;
                break;
            case 4:
                value += (*word & 0x03ffffff) << 2;
                if (((unsigned)(word + 1) & 0xfc000000) != (value & 0xfc000000))
                    PrintMessage(0, "dlopen: Result of patching jmp instruction is outside of range of possible jump. "
                                    "(%x vs. %x) Aborting.\n", word + 1, value);
                *word = (*word & 0xfc000000) | ((value >> 2) & 0x03ffffff);
                break;
            case 6:
                *(unsigned short *)word += value;
                break;
            case 5:
                *(unsigned short *)word += value >> 16;
                break;
            case 7:
            case 12:
                PrintMessage(0, "dlopen: Cannot deal with GP relative relocations. Aborting\n");
                break;
            case 8:
                PrintMessage(0, "dlopen: Cannot deal with MIPS_LITERAL relocation yet\n");
                break;
            case 9:
                PrintMessage(0, "dlopen: Cannot deal with MIPS_GOT16 relocation yet\n");
                break;
            case 10:
            case 11:
            // The original's branch tree is balanced for at least two more unhandled types. 13 and 14 are inferred.
            case 13:
            case 14:
            default:
                PrintMessage(0, "dlopen: Cannot deal with relocation type %d yet\n", rel->r_info & 255);
                break;
            }
            ++rel;
        }
    }
    if (failed) {
        PrintMessage(0, "\nPossible causes:\n"
                        "    - You forgot to add the symbol to the global symbol pool before loading\n"
                        "      this ELF.\n"
                        "    - You forgot to provide an address if using an address callback function.\n"
                        "    - You forgot to load another ELF that contains the symbol before loading\n"
                        "      this ELF.\n"
                        "    - If a missing symbol is a rendermethod, you may have forgotten to force\n"
                        "      linkage.  The code does not explicitly reference rendermethods, so the\n"
                        "      linker likes to optimize them out.\n"
                        "    - There is a problem with the ELF file.\n");
        PrintMessage(0, "------------------------------------\n\n");
    }
    RunConstructors();
    mIsResolved = true;
}

// Stand-in. Proven: the pool has a "Model" here that is neither ModelType nor used. Guessed: everything else.
const char *UnknownBeforeInitialize() { return "Model"; }

void DynamicLoader::Initialize(DynamicUserCallback search) {
    int i;
    HashPointer *h = (HashPointer *)EAGLInternal::EAGLMalloc(sizeof(HashPointer), 0);
    h->e = 0;
    h->mpDynamicLoader = this;
    h->next = 0;
    h->strtab = 0;
    h->resolved = false;
    h->symbols_num = 0;
    h->symtab = 0;
    h->sections = 0;
    h->chain = 0;
    h->isOriginal = 0;
    h->pSearchFunction = 0;
    ELFHeader *e = (ELFHeader *)mpData;
    h->e = e;
    e->e_type = Swap16(e->e_type);
    e->e_machine = Swap16(e->e_machine);
    e->e_version = Swap32(e->e_version);
    e->e_entry = Swap32(e->e_entry);
    e->e_phoff = Swap32(e->e_phoff);
    e->e_shoff = Swap32(e->e_shoff);
    e->e_flags = Swap32(e->e_flags);
    e->e_ehsize = Swap16(e->e_ehsize);
    e->e_phentsize = Swap16(e->e_phentsize);
    e->e_phnum = Swap16(e->e_phnum);
    e->e_shentsize = Swap16(e->e_shentsize);
    e->e_shnum = Swap16(e->e_shnum);
    e->e_shstrndx = Swap16(e->e_shstrndx);
    ELFSectionHeader *sections = (ELFSectionHeader *)ELFAddr(e->e_shoff);
    h->symtab = 0;
    h->sections = sections;
    for (i = 0; i < e->e_shnum; i++) {
        ELFSectionHeader *s = &sections[i];
        s->sh_name = Swap32(s->sh_name);
        s->sh_type = Swap32(s->sh_type);
        s->sh_flags = Swap32(s->sh_flags);
        s->sh_addr = Swap32(s->sh_addr);
        s->sh_offset = Swap32(s->sh_offset);
        s->sh_size = Swap32(s->sh_size);
        s->sh_link = Swap32(s->sh_link);
        s->sh_info = Swap32(s->sh_info);
        s->sh_addralign = Swap32(s->sh_addralign);
        s->sh_entsize = Swap32(s->sh_entsize);
        s->sh_voffset = ELFAddr(s->sh_offset);
    }
    char *names = (char *)sections[e->e_shstrndx].sh_voffset;
    for (i = 0; i < e->e_shnum; ++i) {
        const int index = i;
        ELFSectionHeader *s = &sections[index];
        switch (s->sh_type) {
        case 0:
        case 1:
        case 0x70000005:
        case 0x70000006:
        case 0x7ffff420:
        case 0x7ffff421:
            break;
        case 2:
            s->sh_vlink = sections[s->sh_link].sh_voffset;
            if (strcmp(".symtab", names + s->sh_name) == 0) {
                h->symtab = (ELF32_Sym *)s->sh_voffset;
                h->symbols_num = (int)s->sh_size / (int)sizeof(ELF32_Sym);
            }
            break;
        case 3:
            if (strcmp(".strtab", names + s->sh_name) == 0) {
                h->strtab = (char *)s->sh_voffset;
                char *p = h->strtab;
                int remaining = s->sh_size;
                while (remaining > 0) {
                    const char *delimiter = ":::";
                    int len = strlen(p);
                    if (p[0] == '_' && p[1] == '_') {
                        char *name = p + 2;
                        char *separator = strstr(name, delimiter);
                        if (separator) {
                            char type[128];
                            *separator = 0;
                            strcpy(type, name);
                            name = separator + strlen(delimiter);
                            int n = strlen(name) + 1;
                            memmove(p, name, n);
                            name = p + n;
                            *name = 127;
                            strcpy(name + 1, type);
                        }
                    }
                    p += len + 1;
                    remaining -= len + 1;
                }
            }
            break;
        case 4:
            if (s->sh_size)
                PrintMessage(0, "dlopen: non empty SHT_RELA section seen. Not supported.\n");
            break;
        case 5:
            PrintMessage(0, "dlopen: SHT_HASH section seen. Not supported.\n");
            break;
        case 6:
            PrintMessage(0, "dlopen: SHT_HASH section seen. Not supported.\n");
            break;
        case 9:
            s->sh_vinfo = sections[s->sh_info].sh_voffset;
            s->sh_vlink = sections[s->sh_link].sh_voffset;
            break;
        case 8:
            if (s->sh_size)
                PrintMessage(0, "dlopen: SHT_NOBITS section with data seen. Not supported.\n");
            break;
        case 10:
            PrintMessage(0, "dlopen: SHT_SHLIB section seen. Not supported.\n");
            break;
        case 11:
            PrintMessage(0, "dlopen: SHT_DYNSYM section seen. Not supported.\n");
            break;
        default:
            PrintMessage(0, "Unknown section type %d (section %d). Aborting dynamic loading.\n",
                         s->sh_type, index);
            break;
        }
        // Restoring the section cursor here keeps the increment after dispatch.
        i = index;
    }
    if (!h->symtab)
        PrintMessage(0, "dlopen: Failed to find a symbol table. Aborting\n");
    h->pSearchFunction = search;
    for (i = 255; i >= 0; i--)
        h->hash[i] = -1;
    h->chain = (unsigned long *)EAGLInternal::EAGLMalloc(h->symbols_num * sizeof(unsigned long),
                                                         "EAGL::dynamic symbols");
    h->isOriginal =
        (bool *)EAGLInternal::EAGLMalloc(h->symbols_num * sizeof(bool), "EAGL::dynamic symbols 2");
    for (i = 0; i < h->symbols_num; i++) {
        ELF32_Sym *s = h->symtab;
        s[i].st_name = Swap32(s[i].st_name);
        s[i].st_value = Swap32(s[i].st_value);
        s[i].st_size = Swap32(s[i].st_size);
        s[i].st_shndx = Swap16(s[i].st_shndx);
        unsigned long hash = elfhash(h->strtab + s[i].st_name);
        h->chain[i] = h->hash[hash];
        h->hash[hash] = i;
        unsigned index = s[i].st_shndx;
        if (index > 0 && index < e->e_shnum)
            h->isOriginal[i] = true;
        else
            h->isOriginal[i] = false;
    }
    h->next = hashhead;
    if (hashhead)
        hashhead->prev = h;
    h->prev = 0;
    hashhead = h;
    handle = h;
}

bool DynamicLoader::GetAddr(const char *type, const char *name, void *&result) const {
    result = 0;
    HashPointer *h = (HashPointer *)handle;
    if (!h)
        return false;
    const char *text = name;
    ELF32_Sym *s = h->symtab;
    unsigned long bin = 0;
    unsigned long table = (unsigned long)h->hash;
    // Same ELF hash as elfhash(), kept next to the four-byte bucket lookup.
    while (*text) {
        bin = bin * 16 + *text;
        text++;
        unsigned long bits = bin & 0xf0000000;
        if (bits)
            bin ^= bits >> 24;
        bin &= ~bits;
    }
    bin &= 255;
    unsigned long i = *(unsigned long *)(table + (bin << 2));
    while (i != (unsigned long)-1) {
        if (i > h->symbols_num) {
            PrintMessage(
                0, "DynamicLoader::GetAddr() -- INTERNAL ERROR: Bad i value %d (chain size %d)!\n",
                i, h->symbols_num);
        } else {
            const char *symbolName = &h->strtab[s[i].st_name];
            const char *symbolType = symbolName + strlen(name) + 1;
            if (*symbolType == 127)
                symbolType++;
            else
                symbolType--;
            if (strcmp(name, symbolName) == 0 && strcmp(type, symbolType) == 0) {
                int section = s[i].st_shndx;
                if (s[i].st_other == 1) {
                    result = (void *)s[i].st_value;
                    return true;
                } else if (section > 0 && section < h->e->e_shnum) {
                    result = (void *)(h->sections[section].sh_offset + s[i].st_value);
                    return true;
                }
            }
        }
        i = h->chain[i];
    }
    if (mSearchCallback) {
        bool valid = false;
        result = mSearchCallback(name, valid);
        if (valid)
            return true;
    }
    return false;
}

DynamicLoader::Symbol DynamicLoader::GetSymbol(int i) const {
    DynamicLoader::Symbol r;
    HashPointer *h = reinterpret_cast<HashPointer *>(handle);
    r.name = 0;
    r.data = 0;
    if (!h) {

        return r;
    }
    ELF32_Sym *s = h->symtab;
    if (i < 0 || i >= h->symbols_num) {

        return r;
    }
    r.name = &h->strtab[s[i].st_name];
    r.type = &h->strtab[s[i].st_name] + strlen(r.name);
    r.type++;
    if (r.type[0] == 0x7F) {
        r.type++;
    } else {
        r.type--;
    }
    r.isInternalRef = (unsigned int)(s[i].st_other - 2) > 3;

    int iIndex = s[i].st_shndx;
    if (s[i].st_other == 1) {
        r.data = reinterpret_cast<void *>(s[i].st_value);
    } else if (iIndex > 0 && iIndex < h->e->e_shnum) {
        r.data = reinterpret_cast<void *>(h->sections[iIndex].sh_offset + s[i].st_value);
    }

    return r;
}

} // namespace EAGL

static void *dlsym(void *handle, const char *name) {
    EAGL::HashPointer *h = reinterpret_cast<EAGL::HashPointer *>(handle);
    EAGL::ELF32_Sym *s = h->symtab;
    unsigned long j = h->hash[EAGL::elfhash(name)];

    while (j != -1) {
        if (j > h->symbols_num)
            EAGL::PrintMessage(0, "dlsym: Internal error. Bad j value %d (chain size %d)!\n", j,
                               h->symbols_num);
        if (h->isOriginal[j] && strcmp(name, &h->strtab[s[j].st_name]) == 0) {
            int iIndex = s[j].st_shndx;
            if (iIndex > 0 && iIndex < h->e->e_shnum) {
                return reinterpret_cast<void *>(h->sections[iIndex].sh_offset + s[j].st_value);
            }
        }
        j = h->chain[j];
    }
    return 0;
}

// The rest is inline in the original's class: the copies follow the startup code.
namespace EAGL {
inline DynamicLoader::DynamicLoader(void *d, unsigned len, void *r, bool delayResolve, DynamicUserCallback cb)
    : mpData((char *)d), mDataLen(len), mpReloc((char *)r), mIsResolved(false), handle(0), nDestructors(0),
      destructors(0), RuntimeAllocDestructors(0), mSearchCallback(cb), mNumPatchAddresses(0),
      mMaxPatchAddresses(0), mpPatchAddresses32(0) {
    Initialize(cb);
    if (!delayResolve)
        Resolve();
    DoVersionCheck();
}
inline bool DynamicLoader::DoVersionCheck() { return true; }
inline DynamicLoader::~DynamicLoader() {
    Release();
    RunDestructors();
    if (mpPatchAddresses32) {
        EAGLInternal::EAGLFree(mpPatchAddresses32, mMaxPatchAddresses);
    }
    mpPatchAddresses32 = 0;
}

inline void DynamicLoader::Release() {
    if (handle) {
        HashPointer *h = reinterpret_cast<HashPointer *>(handle);

        if (h->prev) {
            h->prev->next = h->next;
        } else {
            hashhead = h->next;
        }

        if (h->next) {
            h->next->prev = h->prev;
        }

        if (h->chain) {
            EAGLInternal::EAGLFree(h->chain, h->symbols_num * sizeof(unsigned int));
        }

        if (h->isOriginal) {
            EAGLInternal::EAGLFree(h->isOriginal, h->symbols_num * sizeof(unsigned int));
        }

        // The enclosing handle check establishes a nonnull object here.
        h->~HashPointer();
        HashPointer::operator delete(h, sizeof(*h));
        handle = 0;
    }
    mIsResolved = false;
}

inline void DynamicLoader::RunDestructors() {
    if (destructors) {
        for (int i = nDestructors - 1; i >= 0; i--) {
            destructors[i].d(destructors[i].data);
        }

        EAGLInternal::EAGLFree(destructors, nDestructors * sizeof(*destructors));
        destructors = 0;
    }
    RuntimeAllocDestructorEntry *de = RuntimeAllocDestructors;
    while (de) {
        RuntimeAllocDestructorEntry *tempde = de->next;

        de->d(de->data, de->auxData);
        delete de;

        de = tempde;
    }

    RuntimeAllocDestructors = 0;
}

inline int DynamicLoader::GetCount() const {
    if (!handle) {
        return 0;
    }
    HashPointer *h = reinterpret_cast<HashPointer *>(handle);
    return h->symbols_num;
}

inline void *DynamicLoader::GetElfData() const { return mpData; }

inline bool DynamicLoader::GetNextSymbol(const char *type, int &iIndex, Symbol &result) const {
    for (; iIndex < GetCount(); iIndex++) {
        Symbol s = GetSymbol(iIndex);
        if (strcmp(type, s.type) == 0) {
            result = s;
            iIndex++;
            return true;
        }
    }
    return false;
}

inline bool DynamicLoader::GetNextAddr(const char *type, int &iIndex, void *&addr) const {
    Symbol s;
    if (GetNextSymbol(type, iIndex, s)) {
        addr = s.data;
        return true;
    } else {
        return false;
    }
}

inline const char *DynamicLoader::RegisterVar(const char *name, void *addr) {
    return gSymbolPool.AddSymbol(name, addr);
}
inline void DynamicLoader::UnRegisterVar(const char *name) { gSymbolPool.RemoveSymbol(name); }
inline void *DynamicLoader::GetRegisteredVar(const char *name, bool &valid) {
    return gSymbolPool.Search(name, valid);
}

// Stand-in. Proven: the function's name, which its unused string gives, and its place after dlsym. The three
// mNumPatchAddresses, mMaxPatchAddresses and mpPatchAddresses32 members are its storage. Guessed: its parameter and body.
inline void DynamicLoader::AddPatchAddress(unsigned *address) {
    if (!mpPatchAddresses32)
        mpPatchAddresses32 = (unsigned **)EAGLInternal::EAGLMalloc(mMaxPatchAddresses, "DynamicLoader::AddPatchAddress");
    mpPatchAddresses32[mNumPatchAddresses++] = address;
}
} // namespace EAGL
