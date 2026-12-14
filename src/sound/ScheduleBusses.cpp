// AI-assisted reconstruction from GR8E69. See docs/research/audio-scheduling.md.
#include "SoundManager.h"

extern int g_bDisableSound;

void SoundSchedule::ActivateBuss(unsigned int crc) {
    if (!g_bDisableSound) busses.ActivateBuss(crc);
}

void SoundSchedule::InitBuss() {
    if (!g_bDisableSound) busses.Init();
}

void SoundSchedule::AddBuss(unsigned int crc, unsigned char *row, ColumnMap *columns, int count) {
    if (!g_bDisableSound) busses.AddBuss(crc, row, columns, count);
}
