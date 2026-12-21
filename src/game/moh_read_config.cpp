// AI-assisted GR8E69 reconstruction. See docs/Frontend.md.
#include <dolphin/dvd.h>

int DVDSafeRead(DVDFileInfo *, void *, int, int);

unsigned char *LoadGameConfigFile(int &length) {
    bool found;
    int entry = DVDConvertPathToEntrynum("data/game.cfg");
    found = entry != -1;
    if (!found)
        return 0;
    DVDFileInfo file;
    found = DVDFastOpen(entry, &file) != 0;
    if (!found)
        return 0;
    length = (file.length + 31) & ~31;
    unsigned char *data = new unsigned char[length];
    int size = DVDSafeRead(&file, data, length, 0);
    DVDClose(&file);
    // The short-read path returns null without releasing the original allocation.
    if (size != length)
        return 0;
    return data;
}
