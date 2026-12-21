#ifndef GAME_EAGL_LOADER_MAPS_H
#define GAME_EAGL_LOADER_MAPS_H
// AI-assisted GR8E69 reconstruction. See docs/research/loader-resolution.md.
#include "profile.h"
#include <map>
#include <string>

namespace EALA { class EAGLLoader; }
struct FilenameCompare : _STL::binary_function<_STL::string, _STL::string, bool> {
    bool operator()(const _STL::string &a, const _STL::string &b) const { return a.compare(b) < 0; }
};
typedef _STL::map<_STL::string, EALA::EAGLLoader *, FilenameCompare> FilenameMap;
typedef _STL::map<const void *, EALA::EAGLLoader *> PointerMap;

extern FilenameMap g_mapByFilename __asm__("_45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaa.g_mapByFilename");
extern PointerMap g_mapByPointer __asm__("_45_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaa.g_mapByPointer");

// The GR8E69 comparator belongs to an anonymous namespace. Preserve the two
// instantiated external names when referring to the original STLport methods.
// The SN ABI passes the by-value iterator indirectly. Forward the address of
// the specialization's own iterator copy to the original insertion method.
namespace _STL {
typedef FilenameMap::value_type FilenameEntry;
typedef _Rb_tree<string, FilenameEntry, _Select1st<FilenameEntry>, FilenameCompare,
                 allocator<FilenameEntry> > FilenameTree;
extern void EraseFilenameNodes(FilenameTree *, _Rb_tree_node<FilenameEntry> *)
    __asm__(
        "_M_erase__Q24_STLt8_Rb_tree5ZQ24_STLt12basic_string3ZcZQ24_STLt11char_traits1ZcZQ24_STLt9allocator1Z"
        "cZQ24_STLt4pair2ZCQ24_STLt12basic_string3ZcZQ24_STLt11char_traits1ZcZQ24_STLt9allocator1ZcZPQ24EALA1"
        "0EAGLLoaderZQ24_STLt10_Select1st1ZQ24_STLt4pair2ZCQ24_STLt12basic_string3ZcZQ24_STLt11char_traits1Zc"
        "ZQ24_STLt9allocator1ZcZPQ24EALA10EAGLLoaderZQ245_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaa7Compar"
        "eZQ24_STLt9allocator1ZQ24_STLt4pair2ZCQ24_STLt12basic_string3ZcZQ24_STLt11char_traits1ZcZQ24_STLt9al"
        "locator1ZcZPQ24EALA10EAGLLoaderPQ24_STLt13_Rb_tree_node1ZQ24_STLt4pair2ZCQ24_STLt12basic_string3ZcZQ"
        "24_STLt11char_traits1ZcZQ24_STLt9allocator1ZcZPQ24EALA10EAGLLoader");
extern FilenameTree::iterator InsertFilename(FilenameTree *, FilenameTree::iterator &, const FilenameEntry &)
    __asm__(
        "insert_unique__Q24_STLt8_Rb_tree5ZQ24_STLt12basic_string3ZcZQ24_STLt11char_traits1ZcZQ24_STLt9alloca"
        "tor1ZcZQ24_STLt4pair2ZCQ24_STLt12basic_string3ZcZQ24_STLt11char_traits1ZcZQ24_STLt9allocator1ZcZPQ24"
        "EALA10EAGLLoaderZQ24_STLt10_Select1st1ZQ24_STLt4pair2ZCQ24_STLt12basic_string3ZcZQ24_STLt11char_trai"
        "ts1ZcZQ24_STLt9allocator1ZcZPQ24EALA10EAGLLoaderZQ245_GLOBAL_.N.source_system_EAGLLoader.cppkRaaaa7C"
        "ompareZQ24_STLt9allocator1ZQ24_STLt4pair2ZCQ24_STLt12basic_string3ZcZQ24_STLt11char_traits1ZcZQ24_ST"
        "Lt9allocator1ZcZPQ24EALA10EAGLLoaderGQ24_STLt17_Rb_tree_iterator2ZQ24_STLt4pair2ZCQ24_STLt12basic_st"
        "ring3ZcZQ24_STLt11char_traits1ZcZQ24_STLt9allocator1ZcZPQ24EALA10EAGLLoaderZQ24_STLt16_Nonconst_trai"
        "ts1ZQ24_STLt4pair2ZCQ24_STLt12basic_string3ZcZQ24_STLt11char_traits1ZcZQ24_STLt9allocator1ZcZPQ24EAL"
        "A10EAGLLoaderRCQ24_STLt4pair2ZCQ24_STLt12basic_string3ZcZQ24_STLt11char_traits1ZcZQ24_STLt9allocator"
        "1ZcZPQ24EALA10EAGLLoader");
template <> inline void FilenameTree::_M_erase(_Rb_tree_node<FilenameEntry> *root) {
    EraseFilenameNodes(this, root);
}
template <> inline FilenameTree::iterator FilenameTree::insert_unique(FilenameTree::iterator where,
                                                                      const FilenameEntry &item) {
    return InsertFilename(this, where, item);
}
} // namespace _STL
#endif
