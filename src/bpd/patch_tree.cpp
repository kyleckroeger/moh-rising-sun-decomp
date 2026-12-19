// AI-assisted reconstruction from GR8E69. See docs/BPD.md.
#if defined(DECOMP_COMPARE)
#include "Proximity.h"

void PatchUpPropBSPTreeLeaf(char *, _PropBSPLeaf *);

void PatchUpPropBSPTreeNode(char *base, _PropBSPNode *node) {
    node->lower = base + (unsigned int)node->lower;
    node->upper = base + (unsigned int)node->upper;
    if (node->lowerIsLeaf)
        PatchUpPropBSPTreeLeaf(base, (_PropBSPLeaf *)node->lower);
    else
        PatchUpPropBSPTreeNode(base, (_PropBSPNode *)node->lower);
    if (node->upperIsLeaf)
        PatchUpPropBSPTreeLeaf(base, (_PropBSPLeaf *)node->upper);
    else
        PatchUpPropBSPTreeNode(base, (_PropBSPNode *)node->upper);
}

// Empty lists point back to their own pointer slot in the native record.
void PatchUpPropBSPTreeLeaf(char *base, _PropBSPLeaf *leaf) {
    leaf->indices = leaf->count
        ? (unsigned short *)(base + (unsigned int)leaf->indices) : (unsigned short *)&leaf->indices;
    leaf->field2c = leaf->field2c
        ? (void *)(base + (unsigned int)leaf->field2c) : (void *)&leaf->field2c;
    leaf->field28 = leaf->count06
        ? (void *)(base + (unsigned int)leaf->field28) : (void *)&leaf->field28;
    leaf->field1c = leaf->count08
        ? (void *)(base + (unsigned int)leaf->field1c) : (void *)&leaf->field1c;
    leaf->field24 = leaf->count04
        ? (void *)(base + (unsigned int)leaf->field24) : (void *)&leaf->field24;
}
#endif
