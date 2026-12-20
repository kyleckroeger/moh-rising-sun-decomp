// AI-assisted GR8E69 reconstruction. See docs/research/frontend-menu-events.md.
#include "PackageHandlers.h"
#include <stdio.h>
#include <string.h>

struct MPProfileName {
    char name[12];
    int suffix;
};
extern MPProfileName Names[4];
extern int validProNames;
extern char temp[];

char *GetName(int index) {
    if ((unsigned int)index > 3) return 0;
    if (Names[index].suffix) {
        if (strlen(Names[index].name) > 8) {
            strncpy(temp, Names[index].name, 8);
            temp[8] = '-';
            temp[9] = '0' + Names[index].suffix;
            temp[10] = 0;
            return temp;
        } else {
            sprintf(temp, "%s-%d", Names[index].name, Names[index].suffix);
            return temp;
        }
    }
    return Names[index].name;
}

void AddName(char *name) {
    if (validProNames > 3) return;
    int suffix = 0;
    for (int i = 0; i < validProNames; ++i) {
        if (!strcmp(Names[i].name, name)) {
            if (!Names[i].suffix) Names[i].suffix = 1;
            suffix = Names[i].suffix + 1;
        }
    }
    strcpy(Names[validProNames].name, name);
    Names[validProNames].suffix = suffix;
    ++validProNames;
}
