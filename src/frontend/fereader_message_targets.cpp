// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEPackageReader.h"
#include "FEngStrings.h"
int FEPackageReader::ReadMessageTargetListChunk() {
    FEChunk *chunk = FindChild(root, 0x67726154);
    if (chunk) {
        FETag *tag = (FETag *)(chunk + 1);
        unsigned long index = 0;
        char *end = (char *)tag + FESwap(chunk->size);
        while ((char *)tag < end) {
            switch (FESwapShort(tag->id)) {
            case 0x6354: {
                unsigned long count = FETagLong(tag, 0);
                package->messageTargetCount = count;
                package->messageTargets = new ("source/FEngine/FEPackageReader.cpp:1225") FEMsgTargetList[count];
                break;
            }
            case 0x744d: {
                unsigned long count = (FESwapShort(tag->size) >> 2) - 1;
                package->messageTargets[index].message = FETagLong(tag, 0);
                package->messageTargets[index].Allocate(count);
                unsigned long *guids = (unsigned long *)(tag + 1) + 1;
                for (unsigned long i = 0; i < count; ++i) {
                    FEObject *target = package->FindObjectByGUID(FESwap(*guids++));
                    package->messageTargets[index].AppendTarget(target);
                }
                ++index;
                break;
            }
            }
            tag = (FETag *)((char *)tag + (FESwapShort(tag->size) + 4));
        }
    }
    return 1;
}
