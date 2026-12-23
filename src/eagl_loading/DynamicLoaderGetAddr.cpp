// AI-assisted reconstruction from GR8E69. See docs/Loading.md and src/eagl_loading/NOTICE.
#include "EAGLDynamicLoader.h"
namespace EAGL {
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
} // namespace EAGL
