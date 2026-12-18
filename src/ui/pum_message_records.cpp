// AI-assisted reconstruction from GR8E69 pumhandler.cpp. See docs/Objectives.md.
#include "Objectives.h"
#include "Endian.h"

extern "C" void *DWI_alloc(const char *, int, int);

void CUserMessageTable::CreateUMStructFromFile() {
    char *lengths = (char *)field08;
    char *text = (char *)field04;
    int offset = 2;
    count = *(unsigned short *)lengths;
    unsigned short i = count;
    ChangeEndian(i);
    count = i;
    records = (CUserMessageRecord *)DWI_alloc("source/UserInterface/pumhandler.cpp:1541",
                                             count * sizeof(CUserMessageRecord), 1024);
    for (i = 0; i < count; ++i) {
        unsigned short length = *(unsigned short *)(lengths + offset);
        offset += 2;
        ChangeEndian(length);
        records[i].field06 = 0;
        records[i].text = text;
        records[i].length = length;
        text += length;
    }
}
