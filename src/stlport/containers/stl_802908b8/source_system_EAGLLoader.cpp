// Project explicit instantiations, opaque game pointees.
// AI-assisted integration. See docs/STLport.md.
#include "profile.h"
#include <map>
#include <string>

namespace EALA { class EAGLLoader; }

namespace {
struct Compare {
    bool operator()(const _STL::string& a, const _STL::string& b) const {
        return a < b;
    }
};
}

typedef _STL::pair<const _STL::string, EALA::EAGLLoader*> Entry;
typedef _STL::_Rb_tree<_STL::string, Entry, _STL::_Select1st<Entry>,
                       Compare, _STL::allocator<Entry> > TargetContainer;
template TargetContainer::iterator TargetContainer::_M_insert(
    _STL::_Rb_tree_node_base*, _STL::_Rb_tree_node_base*, const Entry&, _STL::_Rb_tree_node_base*);
template _STL::pair<TargetContainer::iterator, bool>
TargetContainer::insert_unique(const Entry&);
template TargetContainer::iterator TargetContainer::insert_unique(
    TargetContainer::iterator, const Entry&);
