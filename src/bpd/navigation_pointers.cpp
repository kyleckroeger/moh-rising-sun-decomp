// AI-assisted reconstruction from GR8E69. See docs/BPD.md.
#include "BPD.h"
#include "change_endian_impl.h"
#include "offset_ptr_impl.h"

struct BPDLinkEdge;
struct BPDPathFindingBSPBranch;

template void offsetPtr<BPDPathFindingArea>(BPDPathFindingArea *&, int);
template void offsetPtr<PropVec3>(PropVec3 *&, int);
template void offsetPtr<BPDPathFindingBSP>(BPDPathFindingBSP *&, int);
template void ChangeEndian<BPDLinkEdge *>(BPDLinkEdge *&);
template void ChangeEndian<unsigned short *>(unsigned short *&);
template void offsetPtr<unsigned short>(unsigned short *&, int);
template void offsetPtr<BPDLinkEdge>(BPDLinkEdge *&, int);
template void ChangeEndian<BPDPathFindingBSPBranch *>(BPDPathFindingBSPBranch *&);
template void offsetPtr<BPDPathFindingBSPBranch>(BPDPathFindingBSPBranch *&, int);
