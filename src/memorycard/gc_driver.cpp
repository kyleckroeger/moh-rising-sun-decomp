// AI-assisted reconstruction from GR8E69 gc_driver.cpp of the memory-card library: the GameCube driver over the Dolphin SDK's card functions; see docs/Memory.md.
#include "RealmcGCInterface.h"
namespace Realmc {
int GCDriver::MEMCARD_SECTOR_SIZE = 8192;
int GCDriver::mMounted = 0;
int GCDriver::mIsCardPresent = 0;

GCDriver::GCDriver(const ConfigSettings *settings) {
    sectorSize = MEMCARD_SECTOR_SIZE;
    config = settings;
    mMounted = 0;
    mIsCardPresent = 0;
    workArea = settings->memAlloc("GC Memcard Wrk", 0xa000, 32, 0, 0);
    buffer = settings->memAlloc("GC Memcard I/O", sectorSize, 32, 0, 0);
    CARDInit();
}
GCDriver::~GCDriver() {
    config->memFree(workArea);
    config->memFree(buffer);
}

int GCDriver::ConvertCardResult(int result) {
    switch (result) {
    case CARD_RESULT_READY:
        return 0;
    case CARD_RESULT_BUSY:
        return 1;
    case CARD_RESULT_WRONGDEVICE:
        return 2;
    case CARD_RESULT_NOCARD:
        return 3;
    case CARD_RESULT_NOFILE:
        return 4;
    case CARD_RESULT_IOERROR:
        return 5;
    case CARD_RESULT_BROKEN:
        return 6;
    case CARD_RESULT_EXIST:
        return 7;
    case CARD_RESULT_NOENT:
        return 8;
    case CARD_RESULT_INSSPACE:
        return 9;
    case CARD_RESULT_NOPERM:
        return 10;
    case CARD_RESULT_LIMIT:
        return 11;
    case CARD_RESULT_NAMETOOLONG:
        return 12;
    case CARD_RESULT_ENCODING:
        return 13;
    case CARD_RESULT_CANCELED:
        return 14;
    case CARD_RESULT_FATAL_ERROR:
        return 15;
    }
    return 16;
}

GcFileDescriptor *GCDriver::FindFreeFileDescriptor() {
    GcFileDescriptor *file = files;
    for (int i = 0; i < 3; i++) {
        if (file->inUse == 0)
            return file;
        file++;
    }
    return 0;
}

GcFileDescriptor *GCDriver::ConvertFileHandleToDescriptor(OpenFileDescriptor *handle) {
    return static_cast<GcFileDescriptor *>(handle);
}

int GCDriver::CardExists(const CardID &card) {
    long memSize = 0;
    long sectorSize = 0;
    int result;
    do {
        result = CARDProbeEx(card.slot, &memSize, &sectorSize);
        THREAD_yield(1);
    } while (result == CARD_RESULT_BUSY);
    int status = ConvertCardResult(result);
    if (status == 0 && sectorSize != MEMCARD_SECTOR_SIZE)
        status = 2;
    return status;
}

int GCDriver::GetFileBlocks(const CardID &, const FileInfo *info, unsigned int *headerSize) {
    int size = GetIconSize(info) + 68;
    if (info->banner)
        size += GetBannerSize(info);
    size += 4;
    if (headerSize)
        *headerSize = size;
    size += info->size;
    return (size + sectorSize - 1) / (unsigned int)sectorSize;
}

int GCDriver::GetSectorSize(const CardID &card) {
    int remounted = 0;
    int mountedHere = 0;
    CardID previous = mountedCard;
    if (mMounted) {
        if (card.slot != mountedCard.slot) {
            Unmount(mountedCard);
            remounted = 1;
            Mount(card);
        }
    } else {
        mountedHere = 1;
        Mount(card);
    }
    int result = 0;
    unsigned int size = result;
    unsigned int *sizePointer = &size;
    do {
        result = CARDGetSectorSize(card.slot, sizePointer);
        THREAD_yield(1);
    } while (result == CARD_RESULT_BUSY);
    int status = ConvertCardResult(result);
    if (status != 0) {
        if (status == 3)
            size = MEMCARD_SECTOR_SIZE;
    }
    if (remounted) {
        Unmount(card);
        Mount(previous);
    } else if (mountedHere) {
        Unmount(card);
    }
    return size;
}

void GCDriver::CardRemovalCallback(long, long) {
    mIsCardPresent = 0;
}

int GCDriver::Mount(const CardID &card) {
    mMounted = 0;
    long memSize = 0;
    long sectorSize = 0;
    int result;
    do {
        result = CARDProbeEx(card.slot, &memSize, &sectorSize);
        THREAD_yield(1);
    } while (result == CARD_RESULT_BUSY);
    int status = ConvertCardResult(result);
    if (status != 0)
        return status;
    do {
        result = CARDMount(card.slot, workArea, CardRemovalCallback);
        THREAD_yield(1);
    } while (result == CARD_RESULT_BUSY);
    status = ConvertCardResult(result);
    if (status == 0 || status == 13 || status == 6) {
        do {
            result = CARDCheck(card.slot);
            THREAD_yield(1);
        } while (result == CARD_RESULT_BUSY);
        status = ConvertCardResult(result);
        switch (status) {
        case 0:
        case 6:
        case 13:
            mMounted = 1;
            break;
        }
        if (status != 3)
            mIsCardPresent = 1;
        if (mMounted)
            mountedCard = card;
    }
    return status;
}

int GCDriver::Unmount(const CardID &card) {
    if (mMounted) {
        mMounted = 0;
        mIsCardPresent = 0;
        int result;
        do {
            result = CARDUnmount(card.slot);
            THREAD_yield(1);
        } while (result == CARD_RESULT_BUSY);
        return ConvertCardResult(result);
    }
    return 0;
}

int GCDriver::OpenFile(const CardID &card, const FileInfo *info, FileOpenMode mode, OpenFileDescriptor **out) {
    GcFileDescriptor *file = FindFreeFileDescriptor();
    if (!file) return 15;
    *out = 0;
    int status = 15, result = 0, blocks = 0;
    file->Init(card, *info, mode);
    if (card.type != 1) blocks = GetFileBlocks(card, &file->info, (unsigned int *)&file->headerSize);
    bool convert = true;
    if (mode & FileOpenMode_Create) {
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
        file->fileNo = file->cardFile.fileNo;
        CARDGetStatus(file->card.slot, file->fileNo, &file->stat);
        *out = file;
        if (card.type == 1) file->onCard = 0;
        else {
            file->onCard = 1;
            if (mode & FileOpenMode_Create) {
                if (WriteHeaderData(file)) status = 15;
            } else {
                status = VerifyHeaderChecksum(file);
            }
            if (status) { CARDClose(&file->cardFile); file->inUse = 0; *out = 0; }
        }
    }
    return status;
}

int GCDriver::WriteHeaderData(GcFileDescriptor *file) {
    FileInfo *info = &file->info;
    int result = 0;
    if (WriteFile(file, &info->size, 4, 0) == 15)
        result = 15;
    int size = info->size;
    int sum = 0;
    char buffer[32];
    unsigned int i = 0;
    char *p = (char *)&size;
    for (; i < 4; i++)
        sum += *p++;
    int length = info->titleLength;
    if (length > 32)
        length = 32;
    memset(buffer, 0, 32);
    memcpy(buffer, info->title, length);
    if (WriteFile(file, buffer, 32, 0) == 15)
        result = 15;
    i = 0;
    p = buffer;
    for (; i < 32; i++)
        sum += *p++;
    length = info->commentLength;
    if (length > 32)
        length = 32;
    memset(buffer, 0, 32);
    memcpy(buffer, info->comment, length);
    if (WriteFile(file, buffer, 32, 0) == 15)
        result = 15;
    p = buffer;
    for (i = 0; i < 32; i++)
        sum += *p++;
    if (info->banner) {
        unsigned int bytes = GetBannerSize(info);
        if (WriteFile(file, info->banner->data, bytes, 0) == 15)
            result = 15;
        p = info->banner->data;
        for (i = 0; i < bytes; i++)
            sum += *p++;
    }
    if (info->icon) {
        unsigned int bytes = GetIconSize(info);
        if (WriteFile(file, info->icon->data, bytes, 0) == 15)
            result = 15;
        p = info->icon->data;
        for (i = 0; i < bytes; i++)
            sum += *p++;
    }
    if (WriteFile(file, &sum, 4, 0) == 15)
        result = 15;
    return result;
}

int GCDriver::GetBannerSize(const FileInfo *info) {
    int size = 6144;
    if (info->banner->wide)
        size = 3584;
    return size;
}

int GCDriver::GetIconSize(const FileInfo *info) {
    IconInfo *icon = info->icon;
    if (!icon->compact)
        return icon->count * 2048;
    return icon->count * 1536;
}

int GCDriver::WriteFile(OpenFileDescriptor *handle, void *data, int count, int *written) {
    GcFileDescriptor *file = ConvertFileHandleToDescriptor(handle);
    if (!file->onCard) return NGCSportsBioWrite(file, data, count, written);
    if (written) *written = count;
    unsigned char *input = (unsigned char *)data;
    while (count > 0) {
        while (file->position < sectorSize && count > 0) {
            ((unsigned char *)buffer)[file->position++] = *input++;
            count--;
            file->dirty = 1;
        }
        if (file->position == sectorSize) {
            if (file->offset < 0) break;
            int result;
            do {
                result = CARDWrite(&file->cardFile, buffer, sectorSize, file->offset);
                THREAD_yield(1);
            } while (result == CARD_RESULT_BUSY);
            int status = ConvertCardResult(result);
            if (status) return status;
            file->dirty = 0;
            file->offset += sectorSize;
            file->position = 0;
            unsigned int capacity = GetFileBlocks(file->card, &file->info, 0) * sectorSize;
            // Preserve the original comparison, including its apparently unusual direction.
            if (capacity < (unsigned int)file->offset) {
                do {
                    result = CARDRead(&file->cardFile, buffer, sectorSize, file->offset);
                    THREAD_yield(1);
                } while (result == CARD_RESULT_BUSY);
                status = ConvertCardResult(result);
                if (status) return status;
                file->offset += sectorSize;
            } else MEM_clear(buffer, sectorSize);
        }
    }
    return 0;
}

int GCDriver::FlushWriteBuffer(OpenFileDescriptor *handle) {
    int status = 0;
    GcFileDescriptor *file = ConvertFileHandleToDescriptor(handle);
    if (file->position > 0) {
        int end = file->headerSize + file->info.size;
        if (end <= file->offset - sectorSize + file->position) {
            file->position = end % (unsigned int)sectorSize;
            while (file->position < sectorSize) {
                ((char *)buffer)[file->position] = 0;
                file->position++;
            }
        }
        int result;
        do {
            result = CARDWrite(&file->cardFile, buffer, sectorSize, file->offset);
            THREAD_yield(1);
        } while (result == CARD_RESULT_BUSY);
        status = ConvertCardResult(result);
    }
    file->dirty = 0;
    return status;
}

int GCDriver::SetHeaderInfo(GcFileDescriptor *file) {
    memset(&file->stat, 0, sizeof(file->stat));
    file->stat.commentAddr = 4;
    file->stat.iconAddr = 68;
    if (file->info.banner) {
        if (!file->info.banner->wide)
            CARDSetBannerFormat(&file->stat, 2);
        else
            CARDSetBannerFormat(&file->stat, 1);
    } else {
        CARDSetBannerFormat(&file->stat, 0);
    }
    int count = file->info.icon->count;
    if (count < 8) {
        CARDSetIconFormat(&file->stat, count, 0);
        CARDSetIconSpeed(&file->stat, count, 0);
    }
    if (file->info.icon->animation == 2)
        CARDSetIconAnim(&file->stat, 4);
    else if (file->info.icon->animation == 1)
        CARDSetIconAnim(&file->stat, 0);
    int i = 0;
    if (i < count) {
        IconInfo *icon = file->info.icon;
        do {
            if (!icon->compact)
                CARDSetIconFormat(&file->stat, i, 2);
            else
                CARDSetIconFormat(&file->stat, i, 1);
            switch (file->info.icon->speeds[i]) {
            case 1:
                CARDSetIconSpeed(&file->stat, i, 3);
                break;
            case 2:
                CARDSetIconSpeed(&file->stat, i, 2);
                break;
            case 3:
                CARDSetIconSpeed(&file->stat, i, 1);
                break;
            default:
                CARDSetIconSpeed(&file->stat, i, 2);
                break;
            }
            i++;
        } while (i < count);
    }
    int result;
    do {
        result = CARDSetStatus(file->card.slot, file->fileNo, &file->stat);
        THREAD_yield(1);
    } while (result == CARD_RESULT_BUSY);
    int status = ConvertCardResult(result);
    if (status != 0)
        return -1;
    return 0;
}

int GCDriver::ReadFile(OpenFileDescriptor *handle, void *data, int size, int *read) {
    GcFileDescriptor *file = ConvertFileHandleToDescriptor(handle);
    if (!file->onCard)
        return NGCSportsBioRead(file, data, size, read);
    char *target = (char *)data;
    int status = 0;
    int remaining = size;
    if (file->dirty)
        FlushWriteBuffer(handle);
    int limit = (int)file->stat.length;
    int base;
    if (file->offset)
        base = file->offset - sectorSize;
    else
        base = 0;
    while (remaining) {
        int position = base + file->position;
        if (position < 0 || position >= limit) {
            status = 11;
            break;
        }
        if (file->needsRead) {
            int result;
            do {
                result = CARDRead(&file->cardFile, buffer, sectorSize, file->offset);
                THREAD_yield(1);
            } while (result == CARD_RESULT_BUSY);
            status = ConvertCardResult(result);
            if (status)
                break;
            file->offset += sectorSize;
            file->needsRead = status;
        }
        while (file->position < sectorSize && remaining) {
            if (target) {
                *target = ((char *)buffer)[file->position];
                target++;
            }
            remaining--;
            file->position++;
        }
        if (file->position == sectorSize) {
            file->needsRead = 1;
            file->position = 0;
        }
    }
    if (read)
        *read = size - remaining;
    return status;
}

int GCDriver::CloseFile(OpenFileDescriptor *handle) {
    GcFileDescriptor *file = ConvertFileHandleToDescriptor(handle);
    int result;
    if (!file->onCard) {
        result = NGCSportsBioClose(file);
    } else if (file->openMode & FileOpenMode_Create) {
        FlushWriteBuffer(handle);
        do {
            result = CARDClose(&file->cardFile);
            THREAD_yield(1);
        } while (result == CARD_RESULT_BUSY);
        result = ConvertCardResult(result);
        if (result == 0) {
            if (SetHeaderInfo(file) == -1)
                result = 15;
        }
    } else {
        do {
            result = CARDClose(&file->cardFile);
            THREAD_yield(1);
        } while (result == CARD_RESULT_BUSY);
        result = ConvertCardResult(result);
    }
    file->inUse = 0;
    return result;
}

int GCDriver::GetOpenFileSize(OpenFileDescriptor *handle) {
    return ConvertFileHandleToDescriptor(handle)->info.size;
}

int GCDriver::GetFreeCardSpace(const CardID &card, int *freeBlocks, int *freeFiles) {
    long bytes = 0;
    long files = 0;
    int result = 15;
    if (CARDFreeBlocks(card.slot, &bytes, &files) == 0)
        result = 0;
    *freeBlocks = bytes / sectorSize;
    *freeFiles = files;
    return result;
}

int GCDriver::DeleteFile(const CardID &card, const FileInfo *info) {
    int fileNo;
    int result;
    do {
        if (card.type == 1) {
            fileNo = -1;
            result = FindFileNumber((char *)info->name, &fileNo);
            if (result == 0)
                result = ConvertCardResult(CARDFastDelete(card.slot, fileNo));
        } else {
            result = ConvertCardResult(CARDDelete(card.slot, info->name));
        }
        THREAD_yield(1);
    } while (result == 1);
    return result;
}

int GCDriver::RenameFile(const CardID &card, const FileInfo *info, const char *name) {
    int result;
    do {
        result = CARDRename(card.slot, info->name, name);
        THREAD_yield(1);
    } while (result == CARD_RESULT_BUSY);
    return ConvertCardResult(result);
}

int GCDriver::FormatCard(const CardID &card) {
    int result;
    do {
        result = CARDFormat(card.slot);
        THREAD_yield(1);
    } while (result == CARD_RESULT_BUSY);
    return ConvertCardResult(result);
}

int GCDriver::IsCardPresent() {
    return mIsCardPresent;
}

int GCDriver::FindFirst(const CardID &card, FindInfoStruct *info) {
    findInfo = info;
    info->name = 0; info->length = 0; info->time = 0; info->index = 0;
    memset(info->game, 0, 4);
    memset(info->company, 0, 2);
    findInfo->card = card;
    return FindNext();
}
int GCDriver::FindNext() {
    static CARDStatView statInfo;
    while (findInfo->index <= 126) {
        int result;
        do {
            result = CARDGetStatus(findInfo->card.slot, findInfo->index, &statInfo);
            THREAD_yield(1);
        } while (result == CARD_RESULT_BUSY);
        findInfo->index++;
        if (!ConvertCardResult(result)) {
            findInfo->name = statInfo.fileName;
            findInfo->length = statInfo.length;
            *(unsigned int *)findInfo->game = *(unsigned int *)statInfo.gameName;
            *(unsigned short *)findInfo->company = *(unsigned short *)statInfo.company;
            findInfo->time = statInfo.time;
            return 0;
        }
    }
    return 4;
}

int GCDriver::Seek(OpenFileDescriptor *handle, int offset, SeekFrom from) {
    GcFileDescriptor *file = ConvertFileHandleToDescriptor(handle);
    if (!file->onCard)
        return NGCSportsBioSeek(file, offset, from);
    if (file->dirty)
        FlushWriteBuffer(handle);
    switch (from) {
    case SeekFrom_Start:
        offset += file->headerSize;
        break;
    case SeekFrom_Current:
        offset += file->offset - sectorSize + file->position;
        break;
    case SeekFrom_End:
        offset = file->info.size + file->headerSize - offset;
        break;
    }
    if (offset < 0 || offset >= (int)file->stat.length)
        return 11;
    file->offset = offset / sectorSize * sectorSize;
    int position = offset - offset / sectorSize * sectorSize;
    file->needsRead = 1;
    file->position = position;
    return 0;
}

int GCDriver::SetAttributes(CardID card, char *name, FileAttribute attributes) {
    int fileNo = -1;
    int result = FindFileNumber(name, &fileNo);
    if (result == 0) {
        int status;
        do {
            status = CARDSetAttributes(card.slot, fileNo, attributes);
        } while (status == CARD_RESULT_BUSY);
        result = ConvertCardResult(status);
    }
    return result;
}

int GCDriver::FindFileNumber(char *name, int *fileNo) {
    *fileNo = -1;
    int i = 0;
    do {
        char stat[108];
        int result;
        do {
            result = CARDGetStatus(0, i, stat);
            THREAD_yield(1);
        } while (result == CARD_RESULT_BUSY);
        int status = ConvertCardResult(result);
        switch (status) {
        case 0:
            if (strcmp(stat, name) == 0) {
                *fileNo = i;
                return 0;
            }
            break;
        case 4:
        case 10:
            break;
        default:
            return status;
        }
        i++;
    } while (i < 127);
    return 4;
}

int GCDriver::NGCSportsBioSeek(GcFileDescriptor *file, int offset, SeekFrom from) {
    switch (from) {
    case SeekFrom_Start:
        file->offset = offset;
        break;
    case SeekFrom_Current:
        file->offset += offset;
        break;
    }
    if (file->offset < 0 || file->offset >= (int)file->stat.length)
        return 11;
    return 0;
}

int GCDriver::NGCSportsBioRead(GcFileDescriptor *file, void *data, int size, int *read) {
    int result;
    do {
        result = CARDRead(&file->cardFile, data, size, file->offset);
        THREAD_yield(1);
    } while (result == CARD_RESULT_BUSY);
    int status;
    switch (ConvertCardResult(result)) {
    case 0:
        *read = size;
        status = 0;
        file->offset += size;
        break;
    case 11:
        *read = 0;
        status = 0;
        break;
    default:
        *read = size;
        status = 15;
        break;
    }
    return status;
}

int GCDriver::NGCSportsBioWrite(GcFileDescriptor *file, void *data, int size, int *written) {
    int result;
    do {
        result = CARDWrite(&file->cardFile, data, size, file->offset);
        THREAD_yield(1);
    } while (result == CARD_RESULT_BUSY);
    int status = ConvertCardResult(result);
    switch (status) {
    case 0:
        *written = size;
        file->offset += size;
        break;
    case 11:
        *written = 0;
        status = 0;
        break;
    case 10:
        *written = -1;
        status = 0;
        break;
    case 15:
    default:
        *written = 0;
        break;
    }
    return status;
}

int GCDriver::NGCSportsBioClose(GcFileDescriptor *file) {
    int result;
    do {
        result = CARDClose(&file->cardFile);
        THREAD_yield(1);
    } while (result == CARD_RESULT_BUSY);
    int status = ConvertCardResult(result);
    if (status == 0)
        file->inUse = 0;
    return status;
}

int GCDriver::NGCSportsBioCreate(GcFileDescriptor *file) {
    int result;
    do {
        result = CARDCreate(file->card.slot, file->info.name, file->info.size, &file->cardFile);
        THREAD_yield(1);
    } while (result == CARD_RESULT_BUSY);
    switch (result) {
    case CARD_RESULT_READY: file->onCard = 0; file->status = 0; break;
    case CARD_RESULT_FATAL_ERROR: file->status = -1; break;
    case CARD_RESULT_NOCARD: file->status = -2; break;
    case CARD_RESULT_BUSY: file->status = -3; break;
    case CARD_RESULT_EXIST: file->status = -4; break;
    case CARD_RESULT_NOENT: file->status = -5; break;
    case CARD_RESULT_INSSPACE: file->status = -6; break;
    case CARD_RESULT_NAMETOOLONG: file->status = -7; break;
    case CARD_RESULT_IOERROR: file->status = -8; break;
    default: file->status = -10; break;
    }
    return result;
}
int GCDriver::VerifyHeaderChecksum(GcFileDescriptor *file) {
    int status = 15, sum = 0;
    int remaining = file->headerSize - 4;
    int count = MEMCARD_SECTOR_SIZE;
    while (remaining > 0) {
        if (remaining < MEMCARD_SECTOR_SIZE) count = remaining;
        status = ReadFile(file, 0, count, 0);
        if (status) break;
        remaining -= count;
        for (int i = 0; i < count; i++) sum += ((signed char *)buffer)[i];
    }
    if (!status) {
        int expected = 0;
        status = ReadFile(file, &expected, 4, 0);
        if (!status) {
            if (expected == sum)
                status = 0;
            else
                status = 6;
        }
    }
    return status;
}
} // namespace Realmc
