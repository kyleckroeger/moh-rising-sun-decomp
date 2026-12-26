#ifndef EAFILEDEVICE_H
#define EAFILEDEVICE_H

/* What filesys.cpp and filedev.cpp of EA's core library share: a handle and the device under it. The names are the
   original symbols; the handle's members are inferred. */
#include <dolphin/dvd.h>

struct BIGFILEVIEW;

struct HANDLE_def {
    int type;                        /* 2 a file on the disc, 3 one on the debugging host */
    unsigned char unknown04;
    char name[255];
    int unknown104;
    union {
        int file;                    /* the host's descriptor */
        DVDFileInfo dvd;
        struct {
            BIGFILEVIEW* big;
            int unknown10c;
        } entry;
    };
};

void initfiledev();
void killfiledev();
int openfile(const char* name, unsigned int mode, HANDLE_def* handle);
int closefile(HANDLE_def* handle);
int readfile(HANDLE_def* handle, void* buffer, int offset, int size);
int writefile(HANDLE_def* handle, void* buffer, int offset, int size);
int getfilesize(HANDLE_def* handle);
int deletefile(const char* name);
void iFILE_CommandCompleteCallback(int);

#endif
