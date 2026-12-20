// AI-assisted GR8E69 reconstruction. See docs/Startup.md.
#ifndef GAME_STATIC_INITIALIZATION_H
#define GAME_STATIC_INITIALIZATION_H

// SN's file-local entry points have the same spelling in many different files.
// Keep each pair scoped to its own original file record, including when the
// two functions are separated by other code. These are symbol names only.
#define GAME_FILE_INITIALIZER __asm__("__static_initialization_and_destruction_0")

// A .ctors entry calls the file initializer in construction mode at the
// default priority. The suffix identifies the original translation unit.
#define GAME_STARTUP(symbol)                                                  \
    static void startup() __asm__("_GLOBAL_.I." symbol);                       \
    static void startup() { initialize(1, 65535); }                           \
    static void (*startupEntry)() __attribute__((section(".ctors"))) = startup

#endif
