// AI-assisted reconstruction from GR8E69 rtc.cpp: the archive of a level's relocation tables. The file's name comes from the
// symbol table and its allocation labels; member names are inferred from what these functions do with them.
// See docs/Loading.md.
#include "profile.h"
#include "Toilet.h"
#include "DwiNew.h"
#include <algorithm>

inline void *operator new[](unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }

// Stand-in: the linker removed the functions that built an archive. Only their five allocation labels are left, so their
// names, number and work are unknown.
static void RemovedFunction(char **buffers) {
    buffers[0] = new ("source/rtc.cpp:93") char[1];
    buffers[1] = new ("source/rtc.cpp:152") char[1];
    buffers[2] = new ("source/rtc.cpp:162") char[1];
    buffers[3] = new ("source/rtc.cpp:202") char[1];
    buffers[4] = new ("source/rtc.cpp:327") char[1];
}

void CRtcFile::SetArchiveBuffer(char *buffer, void (*function)(void *)) {
    if (!archive) {
        archive = (RtcArchive *)buffer;
        needsDearchive = 1;
        freeFunction = function;
        dearchived = 1;
    }
}

void CRtcFile::DeallocateArchiveBuffer() {
    if (archive) {
        if (!dearchived) {
            for (int i = 0; i < archive->entryCount; i++) {
                if (archive->Entry(i).data)
                    delete[] archive->Entry(i).data;
            }
        }
        if (freeFunction) {
            freeFunction(archive);
            freeFunction = 0;
        } else if (archive) {
            delete[] (char *)archive;
        }
        archive = 0;
    }
}

CRtcFile::~CRtcFile() {
    DeallocateArchiveBuffer();
}

bool CRtcFile::GetRelocationTable(RelocationTable &table) const {
    if (!archive)
        return false;
    table.data = 0;
    table.unknown08 = 0;
    RelocationTable *first = archive->entries;
    RelocationTable *end = &archive->entries[archive->entryCount];
    RelocationTable *found = _STL::lower_bound(first, end, table);
    if (found != end && found->key == table.key) {
        table = *found;
        return true;
    }
    return false;
}

void CRtcFile::Dearchive() {
    if (archive && needsDearchive && dearchived) {
        for (int i = 0; i < archive->entryCount; i++)
            archive->Entry(i).data = (char *)archive + (int)archive->Entry(i).data;
        needsDearchive = 0;
    }
}

int CRtcFile::GetFileSize() const {
    int size = 0;
    if (archive)
        size = archive->fileSize;
    return size;
}
