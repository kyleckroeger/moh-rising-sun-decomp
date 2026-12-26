// AI-assisted GR8E69 reconstruction. See docs/Animation.md and NOTICE.
#include "EAGLAnim/AttributeSupport.h"
namespace EAGLAnim {
struct AttributeEntry {
    unsigned short id, unknown;
    void *value;
};
// The count precedes a sorted sequence of eight-byte records.
struct AttributeTable {
    int count;
    AttributeEntry entries[1];
    const AttributeEntry *Find(AttributeId id) const {
        unsigned int key = id.Value();
        int lo = 0, hi = count - 1;
        while (lo <= hi) {
            int index = (lo + hi) >> 1;
            unsigned int current = (index + entries)->id;
            if (key > current) {
                lo = index + 1;
            } else if (key < current) {
                hi = index - 1;
            } else {
                return index + entries;
            }
        }
        return 0;
    }
};
bool AttributeBlock::GetAttribute(AttributeId id, void *&out) const {
    const AttributeEntry *entry = reinterpret_cast<const AttributeTable *>(this)->Find(id);
    if (entry) {
        out = entry->value;
        return true;
    }
    return false;
}
} // namespace EAGLAnim
