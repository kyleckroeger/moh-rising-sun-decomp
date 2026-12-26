// AI-assisted adaptation of Frontline v1.0, tww/dolphin/os/__ppc_eabi_init.cpp.
// The exit loop also follows Frontline's TWW abort_exit.c.
// Attribution and GR8E69 changes in docs/research/frontline-library.md.
#include <dolphin/base/PPCArch.h>

extern "C" {
void __init_user(void);
static void __init_cpp(void);
typedef void (*voidfunctionptr)();
extern voidfunctionptr _ctors[];

extern voidfunctionptr _dtors[];
void abort(void);
void exit(int status);
void _ExitProcess(void);

void __init_user(void) {
    __init_cpp();
}

static void __init_cpp(void) {
    /**
     *	call static initializers
     */
    voidfunctionptr* constructor;
    for (constructor = _ctors; *constructor; constructor++) {
        (*constructor)();
    }
}

void abort(void) {
    _ExitProcess();
}

static inline void RunDestructors(void) {
    voidfunctionptr* destructor = _dtors;
    while (*destructor) {
        (*destructor)();
        destructor++;
    }
}

void exit(int status) {
    RunDestructors();
    _ExitProcess();
}

void _ExitProcess(void) {
    PPCHalt();
}
}
