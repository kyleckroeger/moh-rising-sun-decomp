// AI-assisted reconstruction from GR8E69 blockcalculator.cpp of the memory-card library: adding up the blocks of files; see docs/research/card-tasks.md.
#include "RealmcGCDriver.h"
namespace Realmc {
BlockCalculatorImp::BlockCalculatorImp() { limit = 0; Clear(); }

void BlockCalculatorImp::Init(GCDriver *value, unsigned int maximum) {
    Clear();
    driver = value;
    limit = maximum;
}
void BlockCalculatorImp::Clear() {
    blocks = 0;
    files = 0;
    hasInfo = 0;
}
void BlockCalculatorImp::SetFileInfo(const CardID &card, const FileInfo &info) {
    blocks += driver->GetFileBlocks(card, &info, 0);
    files++;
    hasInfo = 1;
}
} // namespace Realmc
