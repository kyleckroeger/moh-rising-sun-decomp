// AI-assisted reconstruction from GR8E69 Screen.cpp. See docs/Rendering.md.
#include <stdio.h>
#include <string.h>

extern "C" void *DWI_alloc(const char *, int, int);
extern "C" void DWI_free(void *);
extern const char *g_memLabel;
extern int EAGL_mem_class;

static void *EAGL_new(unsigned int size, const char *name) {
    char label[256];
    if (g_memLabel && !strcmp(g_memLabel, "Effects") && name && !strcmp(name, "EAGL::TAR new"))
        printf("Possible leak");
    if (g_memLabel && !strcmp(g_memLabel, "Player") && name && !strcmp(name, "EAGL::TAR new"))
        printf("Possible leak");
    if (g_memLabel && *g_memLabel && name && *name)
        sprintf(label, "(%s) %s", g_memLabel, name);
    else if (g_memLabel && *g_memLabel)
        sprintf(label, "(%s)EAGL", g_memLabel);
    else if (name && *name)
        sprintf(label, "(top level) %s", name);
    else
        sprintf(label, "(top level) unknown EAGL");
    return DWI_alloc(label, size, EAGL_mem_class);
}

static void EAGL_delete(void *p, unsigned int) { DWI_free(p); }
