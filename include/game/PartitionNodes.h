// The tree of boxes that divides a compartment's models into groups. The classes and their functions are named in the
// symbols; member names are inferred from CCompartment's use. See docs/Loading.md and docs/Rendering.md.
#ifndef GAME_PARTITION_NODES_H
#define GAME_PARTITION_NODES_H
#include "SerializeInput.h"

class CActiveLightIndices;

// An oriented box, stored as packed triples.
struct CompartmentBounds {
    float half[3];
    float right[3];
    float front[3];
    float up[3];
    float center[3];
};

class PartitionNode : public Serializable {
  public:
    enum { Branch, Leaf };            // Values of type.
    enum { Shown = 0x800 };           // In flags: the groups below are visible.
    PartitionNode(const NoInit &) {}  // The stream restores the table pointer of a node that is already in memory.
    virtual const char *ClassName() const { return "PartitionNode"; }
    virtual void Serialize(Serialize::Any &);
    virtual unsigned int SizeOf() const;

    unsigned int type;
    unsigned int flags;
    CompartmentBounds bounds;
};

class BranchNode : public PartitionNode {
  public:
    BranchNode(const NoInit &tag) : PartitionNode(tag) {}
    virtual const char *ClassName() const { return "BranchNode"; }
    virtual void Serialize(Serialize::Any &);
    virtual unsigned int SizeOf() const;

    PartitionNode *children[2];
};

class LeafNode : public PartitionNode {
  public:
    // A group of a model, with the addresses of the variables that its render method reads. InitGeomExt fills them in.
    struct Record {
        unsigned int group;
        unsigned int unknown04;
        unsigned int flags; // 2: use the second lit computation.
        CActiveLightIndices *lights;
        unsigned short *computation;
    };
    struct Group {
        int count;
        Record records[0];
    };
    struct Table {
        int count;
        Group *groups[0]; // One per model.
    };
    LeafNode(const NoInit &tag) : PartitionNode(tag) {}
    virtual const char *ClassName() const { return "LeafNode"; }
    virtual void Serialize(Serialize::Any &);
    virtual unsigned int SizeOf() const;

    Table *table;
    unsigned int unknown4c;
};

inline void PartitionNode::Serialize(Serialize::Any &stream) {
    stream << type << flags;
    stream << bounds.half[0] << bounds.half[1] << bounds.half[2];
    stream << bounds.right[0] << bounds.right[1] << bounds.right[2];
    stream << bounds.front[0] << bounds.front[1] << bounds.front[2];
    stream << bounds.up[0] << bounds.up[1] << bounds.up[2];
    stream << bounds.center[0] << bounds.center[1] << bounds.center[2];
}
inline unsigned int PartitionNode::SizeOf() const { return sizeof(PartitionNode); }

inline void BranchNode::Serialize(Serialize::Any &stream) {
    PartitionNode::Serialize(stream);
    stream << (Serializable *&)children[0] << (Serializable *&)children[1];
}
inline unsigned int BranchNode::SizeOf() const { return sizeof(BranchNode); }

inline Serialize::Any &operator<<(Serialize::Any &stream, LeafNode::Group *&group) {
    if (stream.serialize_ptr(&group, group)) {
        stream.start(group, sizeof(LeafNode::Group) + group->count * sizeof(LeafNode::Record), 4);
        LeafNode::Group *items = group;
        stream << items->count;
        for (int i = 0; i < items->count; ++i) {
            LeafNode::Record &record = items->records[i];
            stream << record.group << record.unknown04 << record.flags << record.lights << record.computation;
        }
        stream.finish(group);
    }
    return stream;
}
inline Serialize::Any &operator<<(Serialize::Any &stream, LeafNode::Table *&table) {
    if (stream.serialize_ptr(&table, table)) {
        stream.start(table, sizeof(LeafNode::Table) + table->count * sizeof(LeafNode::Group *), 4);
        LeafNode::Table *data = table;
        stream << data->count;
        for (int i = 0; i < data->count; ++i)
            stream << data->groups[i];
        stream.finish(table);
    }
    return stream;
}

inline void LeafNode::Serialize(Serialize::Any &stream) {
    PartitionNode::Serialize(stream);
    stream << table;
    stream << unknown4c;
}
inline unsigned int LeafNode::SizeOf() const { return sizeof(LeafNode); }
#endif
