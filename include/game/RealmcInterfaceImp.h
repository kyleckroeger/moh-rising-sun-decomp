// AI-assisted reconstruction of the memory-card library Realmc: the interface's common part and the allocators; see
// docs/research/card-interface-lifecycle.md.
// Class, method and static member names come from the symbol table. Member names and enumerators are inferred.
#ifndef GAME_REALMC_INTERFACE_IMP_H
#define GAME_REALMC_INTERFACE_IMP_H
#include "Realmc.h"
extern "C" {
void *memset(void *, int, unsigned int);
void *memcpy(void *, const void *, unsigned int);
int strcmp(const char *, const char *);
char *strcpy(char *, const char *);
char *strncpy(char *, const char *, unsigned int);
int sprintf(char *, const char *, ...);
void MEM_clear(void *, unsigned int);
int MUTEX_create(void *);
int MUTEX_destroy(void *);
void MUTEX_lock(void *);
void MUTEX_unlock(void *);
int THREAD_create(void *, void (*)(), void *, int, int);
int THREAD_waitexit(void *, int);
void THREAD_yield(int);
}
namespace Realmc {
void SetMemVectors(void *(*)(const char *, int, int, int, int), void (*)(void *));
void SetSizeMemVectors(void *(*)(const char *, int, int, int, int), void (*)(void *, int));
void *AllocateMem(const char *, int, int, int, int);
void FreeMem(void *);

class InterfaceImp : public Interface {
  public:
    ConfigSettings settings; // +0x04
    Locale locale;           // +0x14
    int references;          // +0x1c
    unsigned char mutex[28]; // +0x20
    InterfaceImp(const ConfigSettings &);
    virtual ~InterfaceImp();
    virtual int AddRef();
    virtual int Release();
};
} // namespace Realmc
#endif
