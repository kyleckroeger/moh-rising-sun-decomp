// AI-assisted reconstruction of GR8E69. See docs/research/scene-constraints.md.
#ifdef DECOMP_COMPARE
#include "CollisionConstraints.h"
#include "DwiSceneSort.h"
typedef SClsnConstraint Entry;
typedef bool (*Compare)(const Entry &, const Entry &);
namespace dwi {
template void sort_<Entry *, Entry, Compare>(Entry *, Entry *, Compare, Entry *);
}
#endif
