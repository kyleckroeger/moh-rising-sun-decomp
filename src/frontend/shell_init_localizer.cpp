// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "ShellManager.h"
#include "FELocalizer.h"
#include <stdio.h>

void TLT_ForceLoadFileNormalLocked(bool);
void *TLT_LoadFileNormal(const char *, int *, int);
void TLT_CloseFile(void *);

int ShellManager::InitLocalizer(const char *file, const char *language) {
    if (!file || !language)
        return -1;
    if (localizer->numStrings)
        return -1;
    char path[512], message[512];
    sprintf(path, "Global%s%s%s%s", "@", language, "@", file);
    int size = 0;
    TLT_ForceLoadFileNormalLocked(true);
    void *data = TLT_LoadFileNormal(path, &size, 0);
    TLT_ForceLoadFileNormalLocked(false);
    if (!data) {
        sprintf(message, "ERROR: Failed to load string location file %s\n", path);
        return -1;
    }
    if (!localizer->ReadLocaleData(data, size)) {
        sprintf(message, "ERROR: Failed to load string location file %s\n", path);
        TLT_CloseFile(data);
        return -1;
    }
    TLT_CloseFile(data);
    return 0;
}
