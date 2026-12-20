// AI-assisted C reconstruction of the GR8E69 virtual memory library.
// See docs/research/library-restoration.md.
#include "vm_private.h"

static BOOL g_vmFreePagesExist = TRUE;
static s32 g_vmPageReplacementPolicy = 1;
static u32 g_vmNextPageToSwap;

void VMSetPageReplacementPolicy(s32 policy) {
    g_vmPageReplacementPolicy = policy;
}

void __VMSetNextPageToSwap(u32 page) {
    g_vmNextPageToSwap = page;
}

void __VMSetFreePagesExist(BOOL exist) {
    g_vmFreePagesExist = exist;
}

u32 __VMGetPageToReplace(void) {
    if (g_vmPageReplacementPolicy == 0)
        return __VMPageReplacementLRU();
    if (g_vmPageReplacementPolicy == 1)
        return __VMPageReplacementRandom();
    return __VMPageReplacementFIFO();
}

u32 __VMPageReplacementLRU(void) {
    BOOL dirty, referenced;
    u32 first = g_vmNextPageToSwap;
    u32 page = 0;
    s32 unreferencedDirty = -1;
    s32 referencedClean = -1;
    s32 referencedDirty = -1;
    u32 address;

    if (!g_vmFreePagesExist) {
        for (;;) {
            address = VMBASEGetVirtualAddrFromPageInMRAM(g_vmNextPageToSwap);
            if (address && VMBASEIsPageValid(address)) {
                referenced = VMBASEIsPageReferenced(address);
                dirty = VMBASEIsPageDirty(address);
                if (!referenced && !dirty && !VMBASEIsPageLocked(g_vmNextPageToSwap)) {
                    page = g_vmNextPageToSwap;
                    break;
                }
                if (!referenced && dirty) {
                    if (unreferencedDirty < 0 && !VMBASEIsPageLocked(g_vmNextPageToSwap))
                        unreferencedDirty = g_vmNextPageToSwap;
                } else if (referenced && !dirty) {
                    if (referencedClean < 0 && !VMBASEIsPageLocked(g_vmNextPageToSwap))
                        referencedClean = g_vmNextPageToSwap;
                } else if (referencedDirty < 0 && !VMBASEIsPageLocked(g_vmNextPageToSwap)) {
                    referencedDirty = g_vmNextPageToSwap;
                }
                if (referenced)
                    VMBASESetPageReferenced(address, FALSE);
                if (first == g_vmNextPageToSwap) {
                    if (unreferencedDirty >= 0)
                        page = unreferencedDirty;
                    else if (referencedClean >= 0)
                        page = referencedClean;
                    else if (referencedDirty >= 0)
                        page = referencedDirty;
                    break;
                }
                g_vmNextPageToSwap++;
                if (g_vmNextPageToSwap >= __VMGetNumPagesInMRAM())
                    g_vmNextPageToSwap = 0;
            } else {
                page = g_vmNextPageToSwap;
                break;
            }
        }
    } else {
        page = first;
    }
    g_vmNextPageToSwap++;
    if (g_vmNextPageToSwap >= __VMGetNumPagesInMRAM()) {
        g_vmFreePagesExist = FALSE;
        g_vmNextPageToSwap = 0;
    }
    return page;
}

u32 __VMPageReplacementRandom(void) {
    u32 page;
    do {
        if (g_vmFreePagesExist) {
            page = g_vmNextPageToSwap++;
            if (g_vmNextPageToSwap >= __VMGetNumPagesInMRAM()) {
                g_vmFreePagesExist = FALSE;
                g_vmNextPageToSwap = 0;
            }
        } else {
            u32 pages = __VMGetNumPagesInMRAM();
            page = OSGetTick() % pages;
        }
    } while (VMBASEIsPageLocked(page));
    return page;
}

u32 __VMPageReplacementFIFO(void) {
    u32 page;
    do {
        page = g_vmNextPageToSwap++;
        if (g_vmNextPageToSwap >= __VMGetNumPagesInMRAM()) {
            g_vmFreePagesExist = FALSE;
            g_vmNextPageToSwap = 0;
        }
    } while (VMBASEIsPageLocked(page));
    return page;
}
