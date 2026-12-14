// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "SoundManager.h"

#ifdef DECOMP_COMPARE
int cSoundMan::LoadLevelBus(UberFileHeader *file) {
    int offset = file->columnCount;
    bussColumnCount = offset;
    offset *= sizeof(ColumnMap);
    offset += sizeof(UberFileHeader);
    bussColumns = (ColumnMap *)(file + 1);
    bussRowCount = file->rowCount;
    bussRowSize = file->rowSize;
    bussRows = (unsigned char *)file + offset;
    CreateBusRowCRCMap();
    schedule.InitBuss();
    for (int i = 0; i < bussRowCount; ++i)
        schedule.AddBuss(bussAliases[i].crc, bussAliases[i].row, bussColumns, bussColumnCount);
    return 1;
}
#endif
