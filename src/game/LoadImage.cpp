// AI-assisted reconstruction from GR8E69 LoadImage.cpp: which loading image to show, and the disc's configuration file that
// names the product. See docs/Frontend.md.
#include "profile.h"
#include <map>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <dolphin/dvd.h>

unsigned char *LoadGameConfigFile(int &length);
int DVDSafeRead(DVDFileInfo *file, void *buffer, int length, int offset);

static int g_SkuType = -1;

int GetLoadscreenId(int multiplayer, bool second, bool first, bool none) {
    int id;
    if (multiplayer) {
        if (first)
            id = 4;
        else
            id = 2;
    } else {
        if (second)
            id = 3;
        else
            id = 1;
    }
    if (none)
        id = 0;
    return id;
}

struct ConfigSection {
    char *name, *begin, *end;
    ConfigSection() : name(0), begin(0), end(0) {}
};
int GetSkuType(unsigned char *data, int length) {
    const char *separator = "\r\n";
    ConfigSection sections[64];
    int count = 0;
    int game = 0;
    if (!data || length <= 0)
        return 0;
    // The game parses the padded disc buffer in place.
    data[length - 1] = '\n';
    char *p = strchr((char *)data, '[');
    while (p) {
        ++p;
        char *close = strchr(p, ']');
        if (!close)
            return 0;
        sections[count].name = p;
        *close++ = 0;
        sections[count].begin = close;
        sections[count].end = strchr(close, '[');
        p = sections[count].end;
        if (p)
            --sections[count].end;
        else
            sections[count].end = (char *)data + length;
        if (++count >= 64)
            return 0;
    }

    int i;
    for (i = 0; i < count; ++i) {
        if (!strcasecmp(sections[i].name, "game")) {
            game = i;
            break;
        }
    }
    if (game != i)
        return 0;

    char *value = 0;
    char *key = strstr(sections[game].begin, "sku");
    if (key) {
        char *line = strstr(key, separator);
        if (!line)
            line = sections[game].end;
        value = strchr(key, '=');
        if (!value)
            return 0;
        if (value < line) {
            ++value;
            while (isspace((signed char)*value))
                ++value;
        }
    }
    if (!value)
        return 0;

    // The original copies a fixed span before looking for the line terminator.
    char sku[40];
    memcpy(sku, value, 40);
    char *stop = strstr(sku, separator);
    if (stop)
        *stop = 0;
    if (!strcasecmp(sku, "us"))
        return 0;
    if (!strcasecmp(sku, "multi"))
        return 1;
    if (!strcasecmp(sku, "fre"))
        return 2;
    if (!strcasecmp(sku, "ger"))
        return 3;
    if (!strcasecmp(sku, "spa"))
        return 4;
    if (!strcasecmp(sku, "kr"))
        return 5;
    if (!strcasecmp(sku, "tw"))
        return 6;
    if (!strcasecmp(sku, "jp"))
        return 7;
    return 0;
}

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

void BuildLoadingScreenFileName(char *out, int multiplayer, bool second, bool first, bool none,
                                int mission, int level, int language) {
    int id = GetLoadscreenId(multiplayer, second, first, none);
    GetLoadImageFileName(out, id, mission, level, language);
}

// Stand-ins: before LoadGameConfigFile .rodata holds 0.5, -0.5, 0, 1 | -0.5, 0, 1, 0.5, which no surviving function uses. The
// linker removed the unused functions they belonged to. A function's constants are never repeated, so there were at least
// two; the values suggest the corners and texture coordinates of the image, but what the functions did is unknown.
static float RemovedFunction1(float *v) {
    v[0] = 0.5f;
    v[1] = -0.5f;
    v[2] = 0.0f;
    return 1.0f;
}
static float RemovedFunction2(float *v) {
    v[0] = -0.5f;
    v[1] = 0.0f;
    v[2] = 1.0f;
    return 0.5f;
}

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
