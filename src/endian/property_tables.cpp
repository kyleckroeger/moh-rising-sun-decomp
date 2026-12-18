// AI-assisted reconstruction from GR8E69. See docs/BPD.md.
#include "BPD.h"
#include "change_endian_impl.h"

class FlexPropClassFormat;

template void ChangeEndian<BPDLightVolume *>(BPDLightVolume *&);
template void ChangeEndian<BPDPathFindingArea *>(BPDPathFindingArea *&);
template void ChangeEndian<BPDPathFindingBSP *>(BPDPathFindingBSP *&);
template void ChangeEndian<BPDPathFindingNode *>(BPDPathFindingNode *&);
template void ChangeEndian<BPDPolyPath *>(BPDPolyPath *&);
template void ChangeEndian<void **>(void **&);
template void ChangeEndian<unsigned long>(unsigned long &);
template void ChangeEndian<unsigned long *>(unsigned long *&);
template void ChangeEndian<float *>(float *&);
template void ChangeEndian<PropPlane4 *>(PropPlane4 *&);
template void ChangeEndian<BPDLight *>(BPDLight *&);
template void ChangeEndian<FlexPropClassFormat *>(FlexPropClassFormat *&);
