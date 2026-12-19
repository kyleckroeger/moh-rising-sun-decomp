/* AI-assisted reconstruction of the GR8E69 ProDG allocation diagnostics.
 * These entry points trap unexpected calls from external library code. */
#include <stddef.h>

#if defined(DECOMP_COMPARE)
// OSPanic halts the target. Neither wrapper services the allocation request.
extern void OSPanic(const char* file, int line, const char* msg, ...);

#define ALLOCATION_DIAGNOSTIC(name) \
    "\n*** Library error ***\n" \
    "An external call has been made to '" name "'\n" \
    "Calling function address: 0x%X\n" \
    "Please See the ProDG manual\n"

void* malloc(size_t size) {
    OSPanic(NULL, 0, ALLOCATION_DIAGNOSTIC("malloc"),
            (unsigned int)__builtin_return_address(0) - 4);
}

void free(void* ptr) {
    OSPanic(NULL, 0, ALLOCATION_DIAGNOSTIC("free"),
            (unsigned int)__builtin_return_address(0) - 4);
}
#endif
