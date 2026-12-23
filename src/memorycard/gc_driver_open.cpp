// AI-assisted reconstruction; see docs/research/card-support.md.
#include "RealmcDriver.h"
extern "C" long CARDOpen(long, const char *, void *);
extern "C" long CARDFastOpen(long, long, void *);
extern "C" void THREAD_yield(int);
namespace Realmc {
// Only the observed Init slot is needed; the vptr is at descriptor offset +0x44.
class FileInitView {
public:
    unsigned char prefix[0x44];
    virtual void Clear();
    virtual void Init(const CardID &, const FileInfo &, FileOpenMode);
};
int GCDriver::OpenFile(const CardID &card, const FileInfo *info, FileOpenMode mode, OpenFileDescriptor **out) {
    GcFileDescriptor *file = FindFreeFileDescriptor();
    if (!file) return 15;
    *out = 0;
    int status = 15, result = 0, blocks = 0;
    ((FileInitView *)file)->Init(card, *info, mode);
    if (card.type != 1) blocks = GetFileBlocks(card, &file->info, (unsigned int *)&file->headerSize);
    bool convert = true;
    if (mode & 512) {
        if (card.type == 1) {
            result = NGCSportsBioCreate(file);
        } else {
            status = DeleteFile(card, info);
            if (status != 5) {
                int size = blocks * sectorSize;
                do {
                    result = CARDCreate(card.slot, info->name, size, &file->cardFile);
                    THREAD_yield(1);
                } while (result == CARD_RESULT_BUSY);
            } else {
                result = CARD_RESULT_IOERROR;
            }
        }
    } else {
        do {
            if (card.type == 1) {
                int number = -1;
                status = FindFileNumber((char *)info->name, &number);
                if (!status) result = CARDFastOpen(card.slot, number, &file->cardFile);
                else convert = false;
            } else result = CARDOpen(card.slot, info->name, &file->cardFile);
            THREAD_yield(1);
        } while (result == CARD_RESULT_BUSY);
    }
    if (convert) status = ConvertCardResult(result);
    if (!status) {
        file->inUse = 1;
        file->fileNo = ((int *)&file->cardFile)[1];
        CARDGetStatus(file->card.slot, file->fileNo, &file->stat);
        *out = (OpenFileDescriptor *)file;
        if (card.type == 1) file->onCard = 0;
        else {
            file->onCard = 1;
            if (mode & 512) {
                if (WriteHeaderData(file)) status = 15;
            } else {
                status = VerifyHeaderChecksum(file);
            }
            if (status) { CARDClose(&file->cardFile); file->inUse = 0; *out = 0; }
        }
    }
    return status;
}
}
