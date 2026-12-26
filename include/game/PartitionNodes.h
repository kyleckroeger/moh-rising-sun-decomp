// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#ifndef GAME_PARTITION_NODES_H
#define GAME_PARTITION_NODES_H
#pragma interface
#include "SerializeInput.h"

// Only the serialized widths and sequence are known. Offsets include
// the table pointer restored by the NoInit constructors.
class PartitionNode : public Serializable {
public:
    unsigned int words[17];
    void SerializeFields(Serialize::Any& stream) {
        stream << words[0] << words[1] << words[2] << words[3];
        stream << words[4] << words[5] << words[6] << words[7];
        stream << words[8] << words[9] << words[10] << words[11];
        stream << words[12] << words[13] << words[14] << words[15];
        stream << words[16];
    }
    PartitionNode(const Serializable::NoInit&) {}
#ifdef GAME_WHOLE_FILE
    virtual const char* ClassName() const { return "PartitionNode"; }
#else
    virtual const char* ClassName() const;
#endif
    virtual void Serialize(Serialize::Any&);
    virtual unsigned int SizeOf() const;
};

class BranchNode : public PartitionNode {
public:
    Serializable* children[2];
    BranchNode(const Serializable::NoInit& tag) : PartitionNode(tag) {}
#ifdef GAME_WHOLE_FILE
    virtual const char* ClassName() const { return "BranchNode"; }
#else
    virtual const char* ClassName() const;
#endif
    virtual void Serialize(Serialize::Any&);
    virtual unsigned int SizeOf() const;
};

class LeafNode : public PartitionNode {
public:
    struct Record { unsigned int words[5]; };
    struct Group { int count; Record records[0]; };
    struct Table { int count; Group* groups[0]; };
    Table* table;
    unsigned int unknown_4c;
    LeafNode(const Serializable::NoInit& tag) : PartitionNode(tag) {}
#ifdef GAME_WHOLE_FILE
    virtual const char* ClassName() const { return "LeafNode"; }
#else
    virtual const char* ClassName() const;
#endif
    virtual void Serialize(Serialize::Any&);
    virtual unsigned int SizeOf() const;
};
#endif
