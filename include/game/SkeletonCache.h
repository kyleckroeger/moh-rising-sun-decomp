// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#ifndef GAME_SKELETON_CACHE_H
#define GAME_SKELETON_CACHE_H
#include "CharacterSkeleton.h"
namespace EALA {
namespace Character {
struct SkeletonCacheCompare {
    bool operator()(const CharacterString &a, const CharacterString &b) const { return a < b; }
};
typedef _STL::map<CharacterString, SkeletonData *, SkeletonCacheCompare> SkeletonMap;
extern SkeletonMap cachedData __asm__("_50_GLOBAL_.N.source_Character_SkeletonData.cppoRaaaa.g_mapData");
extern int
    alreadyRegistered __asm__("_50_GLOBAL_.N.source_Character_SkeletonData.cppoRaaaa.alreadyRegistered");

} // namespace Character
} // namespace EALA
#endif
