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
template void TargetContainer::_M_erase(_STL::_Rb_tree_node<Entry>*);
