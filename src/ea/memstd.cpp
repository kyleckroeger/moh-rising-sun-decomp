// This file group has no name in the original symbols; the file name is Frontline's.
// MEM_size: the size recorded in an allocation's block header. MEMBLOCK is
// named by mangled symbols elsewhere in the memory library; its members are
// inferred from offsets and are not original.
struct MEMBLOCK {
    unsigned short magic;
    unsigned short flags;
    int size;
};

extern "C" int MEM_size(void* address) {
    return ((MEMBLOCK*)((char*)address - 16))->size;
}

// The GR8E69 free hook passes this result as the optional allocation name.
extern "C" const char* MEM_name(void*) {
    return 0;
}
