// AI-assisted GR8E69 reconstruction; see docs/research/save-popups.md.
#include "MemoryCardGC.h"
extern "C" { void MEM_clear(void *, unsigned int); void MEM_copy(void *, const void *, unsigned int); }
// Caller-side views. Slot names follow the BlockCalculatorImp symbols; no object is constructed.
class CardBlockCalculatorView {
public:
    virtual void Clear(); virtual int GetResult();
    virtual void SetFileInfo(const Realmc::CardID &, const CardFileInfoView &);
};
void CMemoryCardGC::IssueStart() {
    MohLoader::Instance()->resetEnabled = 0;
    Init();
    operationActive = 1;
    CardStartInfoView &start = startInfo;
    MEM_clear(&start, sizeof(start));
    MEM_copy(&start, &fileInfo, sizeof(fileInfo));

    Realmc::CardID card;
    Realmc::CardID *id = &card;
    id->slot = 0;
    startInfo.unknown38 = 0;
    startInfo.unknown48 = 0;
    startInfo.unknown3c = 0;
    id->type = 0;

    CardBlockCalculatorView *calculator = (CardBlockCalculatorView *)interface->GetBlockCalculator();
    calculator->Clear();
    calculator->SetFileInfo(*id, fileInfo);
    int blocks = calculator->GetResult();
    startInfo.blockCount = blocks;
    startInfo.requiredBlocks = blocks;
    startInfo.requiredFiles = 1;
    interface->TrcStartGame(&start);
    TIMER_elapsedticks();
}
