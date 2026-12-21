// AI-assisted GR8E69 reconstruction. See docs/Frontend.md.
#include <stdio.h>
#include <string.h>

extern int g_SkuType;
unsigned char *LoadGameConfigFile(int &);
int GetSkuType(unsigned char *, int);

void GetLoadImageFileName(char *out, int id, int mission, int level, int language) {
    char name[80], path[80];
    if (g_SkuType == -1) {
        int size;
        unsigned char *data = LoadGameConfigFile(size);
        g_SkuType = GetSkuType(data, size);
        // The original calls the scalar delete entry point here.
        if (data)
            delete data;
    }
    switch (id) {
    case 0:
        if (g_SkuType == 1 && language == -1)
            sprintf(name, "UNDEF.BMP");
        else
            sprintf(name, "START.BMP");
        break;
    case 1:
        sprintf(name, "DEFEAT.BMP");
        break;
    case 2:
        sprintf(name, "VICTORY.BMP");
        break;
    case 3:
        sprintf(name, "RETURN.BMP");
        break;
    case 4:
        sprintf(name, "VICT%d_%d.BMP", mission, level);
        break;
    default:
        sprintf(name, "START.BMP");
    }

    if (g_SkuType == 1) {
        if (language == 3)
            sprintf(path, "DATAITA\\LOADING\\");
        else if (language == 2)
            sprintf(path, "DATASPA\\LOADING\\");
        else
            sprintf(path, "DATA\\LOADING\\");
    } else {
        sprintf(path, "DATA\\LOADING\\");
    }
    sprintf(out, "%s%s", path, name);
    for (char *p = out; *p; ++p) {
        if (*p == '\\')
            *p = '/';
    }
    strlwr(out);
    char *extension = strstr(out, ".bmp");
    if (extension)
        strcpy(extension, ".gsh");
}

int GetLoadscreenId(int, bool, bool, bool);

void BuildLoadingScreenFileName(char *out, int multiplayer, bool second, bool first, bool none,
                                int mission, int level, int language) {
    int id = GetLoadscreenId(multiplayer, second, first, none);
    GetLoadImageFileName(out, id, mission, level, language);
}
