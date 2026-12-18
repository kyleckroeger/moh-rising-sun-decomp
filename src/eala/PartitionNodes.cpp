// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "profile.h"
#include "PartitionNodes.h"
#include "RegisterSerializable.h"

const char* PartitionNode::ClassName() const { return "PartitionNode"; }
const char* BranchNode::ClassName() const { return "BranchNode"; }
const char* LeafNode::ClassName() const { return "LeafNode"; }

void PartitionNode::Serialize(Serialize::Any& stream) {
    SerializeFields(stream);
}

unsigned int PartitionNode::SizeOf() const { return sizeof(PartitionNode); }

void BranchNode::Serialize(Serialize::Any& stream) {
    SerializeFields(stream);
    stream << children[0] << children[1];
}

unsigned int BranchNode::SizeOf() const { return sizeof(BranchNode); }

typedef LeafNode::Table Table;
typedef LeafNode::Group Group;
typedef LeafNode::Record Record;

static inline void WriteGroup(Serialize::Any& stream, Group*& group) {
    if (stream.serialize_ptr(&group, group)) {
        stream.start(group, sizeof(Group) + group->count * sizeof(Record), 4);
        Group* items = group;
        stream << items->count;
        for (int j = 0; j < items->count; ++j) {
            Record& record = items->records[j];
            stream << record.words[0] << record.words[1] << record.words[2]
                   << record.words[3] << record.words[4];
        }
        stream.finish(group);
    }
}

static inline void WriteTable(Serialize::Any& stream, Table*& table) {
    if (stream.serialize_ptr(&table, table)) {
        stream.start(table, sizeof(Table) + table->count * sizeof(Group*), 4);
        Table* data = table;
        stream << data->count;
        for (int i = 0; i < data->count; ++i) {
            WriteGroup(stream, data->groups[i]);
        }
        stream.finish(table);
    }
}

void LeafNode::Serialize(Serialize::Any& stream) {
    SerializeFields(stream);
    WriteTable(stream, table);
    stream << unknown_4c;
}

unsigned int LeafNode::SizeOf() const { return sizeof(LeafNode); }

template class RegisterSerializable<LeafNode>;
template class RegisterSerializable<BranchNode>;
template class RegisterSerializable<PartitionNode>;
