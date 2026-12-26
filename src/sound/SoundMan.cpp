// The sound manager (SoundMan.cpp): a level's sound and buss tables, choosing the entries for an alias, and the streams.
// AI-assisted reconstruction from GR8E69; see docs/Sound.md and docs/research/audio-scheduling.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "CRC.h"
#include "SoundEntryLists.h"
#include "SoundEntryPool.h"
#include "SND.h"
#include "EACore.h"
#include <stdio.h>

bool TLT_FileExists(const char *);
extern "C" int DWI_free(void *);
long long MathFunRandomI64(long long, long long);

cSoundMan::cSoundMan()
    : columns(0), hasBankTable(0), field_80b4(1.0f), soundVolume(1.0f) {
    levelStreamHandle = -1;
    soundZone = 0;
    streamCount = 0;
    streamBufferSize = 0;
    streamsReady = 0;
    levelNumber = 0;
    levelVariant = 0;
    field_86f8 = 0;
    field_86f4 = 0.0f;
    paused = 0;
    for (int i = 0; i < 4; i++) {
        streamBuffers[i] = 0;
        streams[i] = -12;
    }
    memset(&bankTable, 0, sizeof(bankTable));
}

void cSoundMan::InitLevel(unsigned char *data, unsigned char *buss, int level, int variant) {
    levelNumber = level;
    levelVariant = variant;
    soundZone = 0;
    paused = 0;
    soundData = data;
    LoadLevelUbr((UberFileHeader *)data);
    VerifyLevelBanks();
    if (buss) {
        bussFile = (UberFileHeader *)buss;
        LoadLevelBus((UberFileHeader *)buss);
    }
}

int cSoundMan::LoadLevelStreamFile(const char *name) {
    TLT_FileExists(name);
    FILESYS_addbigsync(name, 0, 50, &levelStreamHandle);
    levelStreamHeader = FILE_loadbigheader(name, 1024);
    strcpy(levelStreamName, name);
    return 0;
}

void cSoundMan::RemoveLevelStreamFile() {
    FILESYS_delbigsync(levelStreamHandle, 50);
    DWI_free(levelStreamHeader);
    levelStreamHandle = -1;
    levelStreamHeader = 0;
}

int cSoundMan::LoadLevelUbr(UberFileHeader *file) {
    int offset = file->columnCount;
    columnCount = offset;
    offset *= sizeof(ColumnMap);
    offset += sizeof(UberFileHeader);
    columns = (ColumnMap *)(file + 1);
    rowCount = file->rowCount;
    rowSize = file->rowSize;
    rows = (unsigned char *)file + offset;
    slotMap = (short *)(rows + rowSize * rowCount);
    if (file->hasBankTable) {
        int skip = file->slotCount * sizeof(short);
        SoundBankTable *table = (SoundBankTable *)((unsigned char *)slotMap + skip);
        bankTable = *table;
        hasBankTable = 1;
    } else {
        hasBankTable = 0;
    }
    CreateRowCRCMap();
    return 1;
}

int cSoundMan::LoadLevelBus(UberFileHeader *file) {
    int offset = file->columnCount * sizeof(ColumnMap) + sizeof(UberFileHeader);
    bussColumnCount = file->columnCount;
    unsigned char *rows = (unsigned char *)file + offset;
    bussColumns = (ColumnMap *)(file + 1);
    bussRowCount = file->rowCount;
    bussRowSize = file->rowSize;
    bussRows = rows;
    CreateBusRowCRCMap();
    schedule.InitBuss();
    for (int i = 0; i < bussRowCount; ++i)
        schedule.AddBuss(bussAliases[i].crc, bussAliases[i].row, bussColumns, bussColumnCount);
    return 1;
}

void cSoundMan::CreateRowCRCMap() {
    for (int i = 0; i < rowCount; i++) {
        aliases[i].row = rows + i * rowSize;
        aliases[i].crc = GetUbrCRC(aliases[i].row, SoundUberTask_Sound);
    }
}

void cSoundMan::CreateBusRowCRCMap() {
    for (int i = 0; i < bussRowCount; i++) {
        bussAliases[i].row = bussRows + i * bussRowSize;
        bussAliases[i].crc = GetBussCRC(bussAliases[i].row, SoundUberTask_Buss);
    }
}

unsigned int cSoundMan::GetUbrCRC(unsigned char *row, ESoundUberTask task) {
    int i;
    for (i = 0; i < columnCount; i++) {
        if (task == SoundUberTask_Sound && columns[i].type == 6)
            break;
    }
    unsigned int crc = 0;
    if (task == SoundUberTask_Sound)
        crc = *(unsigned int *)(row + columns[i].offset);
    return crc;
}

unsigned int cSoundMan::GetBussCRC(unsigned char *row, ESoundUberTask task) {
    int i;
    for (i = 0; i < bussColumnCount; i++) {
        if (task == SoundUberTask_Buss && bussColumns[i].type == 6)
            break;
    }
    unsigned int crc = 0;
    if (task == SoundUberTask_Buss)
        crc = *(unsigned int *)(row + bussColumns[i].offset);
    return crc;
}

void cSoundMan::SetSfxVol(float gain) {
    if (!(gain >= 0.0f))
        gain = 0.0f;
    if (!(gain <= 1.0f))
        gain = 1.0f;
    soundVolume = gain;
    dwi::list<SoundEntryStream *> storage;
    storage.reserve(10);
    dwi::list<SoundEntryStream *> &streams = storage;
    schedule.GetAllStreams(streams);
    for (dwi::list<SoundEntryStream *>::iterator it = storage.begin(); it != storage.end(); it++)
        (*it)->SetVolume((*it)->volume);
}

int cSoundMan::SearchForAlias(unsigned int crc) {
    short low = 0;
    short high = rowCount - 1;
    short middle = 0;

    while (low <= high) {
        middle = (low + high) / 2;
        if (aliases[middle].crc == crc) break;
        if (aliases[middle].crc > crc) high = middle - 1;
        else low = middle + 1;
    }
    if (low <= high) return middle;
    return -1;
}

static inline void SetBankMask(SoundEntry &bank, int mask) { bank.bankMask = mask; }

char cSoundMan::GetMultSettings(unsigned char *row, int &stream, int &weight, int &percent) {
    unsigned char group = 0;
    weight = 0;
    int byteValue = 0, wordValue = 0;
    short found = 0;
    int mask = 0;
    for (int i = 0; i < columnCount; i++) {
        unsigned char *field = row + columns[i].offset;
        switch ((unsigned int)columns[i].type) {
        case 0:
        case 1: byteValue = *(signed char *)field; break;
        case 4: wordValue = *(int *)field; break;
        }
        switch (columns[i].nameCRC) {
        case 0xc016bada:
            group = byteValue;
            found++;
            break;
        case 0xa9b0ac1e:
            weight = byteValue;
            found++;
            break;
        case 0x32b69800:
            percent = byteValue;
            if (percent <= 0)
                percent = 100;
            found++;
            break;
        case 0x7fff5f24:
            mask = wordValue;
            found++;
            break;
        }
        if (found == 4)
            break;
    }
    if (!(mask & 0x80000000)) {
        SoundEntryBank bank;
        SetBankMask(bank, mask);
        if (bankMan.GetBankHandle(bank) == -12)
            weight = -1;
        stream = 0;
    } else {
        stream = 1;
    }
    return group;
}

int cSoundMan::GetSoundEntries(SoundEntryPool &pool, unsigned int crc) {
    pool.Clear();
    int added = 0;
    int weights[10], indices[10];
    int stream = -1;
    int percent = 100;
    int row = SearchForAlias(crc);
    int count = 0;
    int firstStream = -1;
    int status = -1;
    if (row != -1) {
        if (row > 0) {
            for (int i = row; i >= 0; i--) {
                if (aliases[i].crc != crc) {
                    row = i + 1;
                    break;
                }
                if (i == 0)
                    row = 0;
            }
        }
        // Keep the observed alias probe before the row bound. This expects a sentinel.
        while (aliases[row].crc == crc && row < rowCount && added < pool.capacity) {
            int group = GetMultSettings(aliases[row].row, stream, weights[count], percent);
            if (status == -1) {
                int pick = MathFunRandomI64(0, 100);
                status = -2;
                if (pick > percent)
                    return 0;
            }
            if (stream != -1 && firstStream == -1)
                firstStream = stream;
            int selected;
            if (group > 0) {
                // Like the original, this expects valid groups of at most ten rows.
                indices[0] = -1;
                while (row < rowCount &&
                       group == GetMultSettings(aliases[row].row, stream, weights[count], percent) &&
                       aliases[row].crc == crc) {
                    if (weights[count] != -1 && count < 10) {
                        indices[count] = row;
                        count++;
                    }
                    row++;
                }
                row--;
                selected = indices[0] == -1 ? -1 : indices[SelectGroupEntry(weights, count)];
            } else {
                selected = row;
                if (weights[0] == -1)
                    selected = -1;
            }
            if (selected != -1) {
                SoundEntryBank bank;
                SoundEntryStream streamed;
                SoundEntry *entry;
                if (firstStream == 0)
                    entry = &bank;
                else
                    entry = &streamed;
                entry->SetSoundEntry(aliases[selected].row, columns, columnCount);
                if (firstStream == 0) {
                    bank.field_d8 = bankMan.GetBankHandle(bank);
                    bank.ResolveSlotNum();
                }
                pool.AddEntry(*entry);
                added++;
                status = 1;
            }
            row++;
            count = 0;
        }
    }
    return status;
}

int cSoundMan::SelectGroupEntry(int *weights, int count) {
    int total = 0;
    int low = 0;
    int i = 0;
    if (count > 1) {
        for (; i < count; i++)
            total += weights[i];
        int pick = MathFunRandomI64(0, total);
        int sum = weights[0];
        i = 1;
        if (i < count) {
            do {
                if (pick >= low && pick <= sum)
                    break;
                low = sum;
                sum += weights[i];
                i++;
            } while (i < count);
        }
        return i - 1;
    }
    return 0;
}

int cSoundMan::GetSound(SoundEntryBank &entry, unsigned int alias) {
    int index = SearchForAlias(alias);
    if (index == -1)
        return 0;
    entry.SetSoundEntry(aliases[index].row, columns, columnCount);
    entry.field_d8 = bankMan.GetBankHandle(entry);
    if (entry.GetTypeID() == 0)
        entry.ResolveSlotNum();
    return 1;
}

int cSoundMan::InitStreams(unsigned char *buffer, int size, int count) {
    SNDPLAYOPTS opts;
    streamCount = count;
    streamBufferSize = size / (unsigned char)count;
    SNDplaysetdef(&opts);
    for (int i = 0; i < streamCount; i++) {
        streamBuffers[i] = buffer + i * streamBufferSize;
        int handle = SNDSTRM_create(&opts, 10, 150, streamBuffers[i], streamBufferSize);
        if (handle < 0)
            return -1;
        streams[i] = handle;
    }
    streamsReady = 1;
    return 0;
}

void cSoundMan::ShutdownStreams() {
    for (int i = 0; i < streamCount; i++) {
        SNDSTRM_destroy(streams[i]);
        streamBuffers[i] = 0;
        streams[i] = -12;
    }
    streamsReady = 0;
}

void cSoundMan::PurgeStreams() {
    for (int i = 0; i < streamCount; i++)
        SNDSTRM_purge(streams[i]);
}

int cSoundMan::GetFreeStream() {
    if (streamsReady != 1)
        return -1;
    for (int i = 0; i < streamCount; i++) {
        SNDSTREAMSTATUS status;
        SNDSTRM_status(streams[i], &status);
        if (status.requests == 0)
            return streams[i];
    }
    printf("SOUND ERROR!!! CAN'T ALLOCATE STREAM!\n");
    return -1;
}

void cSoundMan::ServiceStreams() {
    dwi::list<SoundEntryStream *> storage;
    storage.reserve(10);
    dwi::list<SoundEntryStream *> &streams = storage;
    schedule.GetAllStreams(streams);
    for (dwi::list<SoundEntryStream *>::iterator it = storage.begin(); it != storage.end(); it++)
        (*it)->UpdatePlayStatus();
}

// Stand-in for a function that the original linker dropped; only its two constants are known. They are what SetSfxVol
// compares a volume with, which this body repeats.
void cSoundMan::UnknownBeforePauseBankSounds(float gain) {
    if (!(gain >= 0.0f))
        gain = 0.0f;
    if (!(gain <= 1.0f))
        gain = 1.0f;
    field_80b4 = gain;
}

void cSoundMan::PauseBankSounds(bool pause) {
    dwi::list<SoundEntryBank *> storage;
    storage.reserve(150);
    dwi::list<SoundEntryBank *> &banks = storage;
    schedule.GetAllBankSounds(banks);
    SNDSYS_entercritical();
    for (dwi::list<SoundEntryBank *>::iterator it = storage.begin(); it != storage.end(); it++) {
        SoundEntryBank *bank = *it;
        if (pause == true) {
            bank->SetNormSndVol(0.0f);
            bank->SetSndPitch(0);
        } else {
            if (bank->field_04 != 1) {
                bank->SetVolume(bank->volume);
                bank->SetPitch(bank->pitch);
            }
            bank->SetNormSndVol(bank->currentVolume);
            bank->SetSndPitch(bank->pitch);
        }
    }
    SNDSYS_leavecritical();
    paused = pause;
}

// The names are built and never used: whatever checked them is gone from this build.
void cSoundMan::VerifyLevelBanks() {
    for (int i = 1; i <= 32; i++) {
        if (bankTable.banks[i - 1]) {
            char path[128];
            char name[128];
            sprintf(path, "data\\%d\\%d_%d\\", levelNumber, levelNumber, levelVariant);
            if (i == 31)
                sprintf(name, "%s%d%dscr.abk", path, levelNumber, levelVariant);
            else if (i == 32)
                sprintf(name, "%s%d%dstr.ast", path, levelNumber, levelVariant);
            else
                sprintf(name, "%s%d%dl%d.abk", path, levelNumber, levelVariant, i);
        }
    }
}
