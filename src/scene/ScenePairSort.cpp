// AI-assisted reconstruction of GR8E69. See docs/research/scene-constraints.md.
#ifdef DECOMP_COMPARE
#include "SceneNode.h"
#include "DwiSceneSort.h"
typedef CScene::UNodePair Entry;
typedef bool (*Compare)(const Entry &, const Entry &);
namespace dwi {
template void sort_<Entry *, Entry, Compare>(Entry *, Entry *, Compare, Entry *);
}
#endif
