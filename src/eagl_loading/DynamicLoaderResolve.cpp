// AI-assisted GR8E69 reconstruction using the CC0 loader declarations. See NOTICE
// and docs/research/loader-resolution.md.
#include "EAGLDynamicLoader.h"

extern void *dlsym(void *, const char *);
extern const char gRuntimeAllocType[];

namespace EAGL {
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
} // namespace EAGL
