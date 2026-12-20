// AI-assisted reconstruction from GR8E69 Moh3.cpp. See docs/GameLoop.md.
#include "MohLoader.h"
#include "MohModule.h"
#include <string.h>
#include <dolphin/dvd.h>

extern "C" {
void VISetBlack(int);
void VIFlush();
void VIWaitForRetrace();
void GXAbortFrame();
void DCFlushRangeNoSync(void *, unsigned int);
void ICInvalidateRange(void *, unsigned int);
void PPCSync();
void OSResetSystem(int, unsigned int, int);
void PAD_restore();
void MEM_restore();
}

extern unsigned char headerMem[];
int DVDSafeRead(DVDFileInfo *, void *, int, int);

void MohLoaderGc::LoadModule(const char *name) {
    ModuleImage *module = (ModuleImage *)(((unsigned int)headerMem + 31) & ~31);
    bool ok;
    do {
        DVDFileInfo file;
        int entry = DVDConvertPathToEntrynum(name);
        ok = entry != -1;
        if (ok) {
            ok = DVDFastOpen(entry, &file) != 0;
            if (ok) {
                if (DVDSafeRead(&file, module, 4096, 0) == 4096) {
                    const ModuleSection *section = (const ModuleSection *)((const char *)module + module->sectionTable);
                    int count = module->sectionCount;
                    for (int i = 0; i < count; i++) {
                        void *address = section->address;
                        int memorySize = section->memorySize;
                        int fileSize = (section->fileSize + 31) & ~31;
                        memset(address, 0, memorySize);
                        if (fileSize > 0) {
                            while (DVDSafeRead(&file, address, fileSize, section->fileOffset) != fileSize) {}
                        }
                        memorySize = (memorySize + 31) & ~31;
                        section++;
                        DCFlushRangeNoSync(address, memorySize);
                        ICInvalidateRange(address, memorySize);
                    }
                    PPCSync();
                }
            }
        }
        // The original always closes here, including the lookup and open failure paths.
        ok = DVDClose(&file) != 0;
        if (IsResetConsoleRequested())
            ResetConsole();
    } while (!ok);
    VISetBlack(1);
    VIFlush();
    VIWaitForRetrace();
    if (IsResetConsoleRequested())
        ResetConsole();
    PAD_restore();
    MEM_restore();
    GXAbortFrame();
    VIWaitForRetrace();
    OSResetSystem(2, 0x80000000, 0);
    SetReturningFlag();
    module->entry();
}
