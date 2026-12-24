// The original passes MEMCLASS_create's result through r3.
// The type is inferred from its implementation and Frontline's callers.
extern "C" int MEMCLASS_create(int, const char*, void*, int, int, int, int, bool, bool, bool);

extern "C" int MEM_initadr(void* address, int size) {
    return MEMCLASS_create(0, "RAM", address, size, 32, 32, 0, false, false, true);
}
