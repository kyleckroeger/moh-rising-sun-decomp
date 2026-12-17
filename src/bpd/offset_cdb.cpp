// AI-assisted reconstruction from GR8E69. See docs/BPD.md.
#include "offset_ptr_impl.h"

struct CDBTri;
struct CDBTriGroup;
struct CDBLeafNode;
struct CDBBranchNode;
struct CDBMaterial;
struct CDBVector;
struct CDBNode;

template void offsetPtr<CDBTri>(CDBTri *&, int);
template void offsetPtr<CDBTriGroup>(CDBTriGroup *&, int);
template void offsetPtr<CDBLeafNode>(CDBLeafNode *&, int);
template void offsetPtr<CDBBranchNode>(CDBBranchNode *&, int);
template void offsetPtr<CDBMaterial>(CDBMaterial *&, int);
template void offsetPtr<CDBVector>(CDBVector *&, int);
template void offsetPtr<CDBNode>(CDBNode *&, int);
