// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "SoundManager.h"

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
