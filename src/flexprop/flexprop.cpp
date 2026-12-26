// AI-assisted reconstruction from GR8E69 flexprop.cpp: the property classes and properties of a level file, the accessors of
// one property, and the string table they share. See docs/FlexProp.md.
#include "profile.h"
#include <map>
#include <string>
#include <vector>
#include <stdlib.h>
#include <string.h>
#include "CRC.h"
#include "DwiNew.h"
#include "Endian.h"
#include "FlexProp.h"
#include "FlexPropDatabase.h"
#include "StringTable.h"

extern const char kCLASS_MATRIX_NAME[] = "basis";

static _STL::map<_STL::string, FlexPropClassFormat *> g_classes;
static _STL::map<_STL::string, FlexPropFormat *> g_properties_map;
static _STL::vector<FlexPropFormat *> g_properties;
static _STL::vector<FlexPropFormat *>::iterator g_properties_iterator;

void FlexPropDatabase::LoadClasses(void *buffer, int count) {
    _STL::map<_STL::string, FlexPropClassFormat *>::iterator it;
    FlexPropClassFormat *record = static_cast<FlexPropClassFormat *>(buffer);
    for (int i = 0; i < count; ++i) {
        ChangeEndian(record->name);
        ChangeEndian(record->recordSize);
        ChangeEndian(record->count);
        ChangeEndian(record->parent);
        for (int j = 0; j < record->count; ++j) {
            ChangeEndian(record->fields[j].type);
            ChangeEndian(record->fields[j].offset);
            ChangeEndian(record->fields[j].crc);
        }
        record->name = g_pStringTable->LookupString(reinterpret_cast<int>(record->name));
        it = g_classes.find(record->name);
        g_classes[record->name] = record;
        record = reinterpret_cast<FlexPropClassFormat *>(
            reinterpret_cast<char *>(record) + record->recordSize);
    }
    for (it = g_classes.begin(); it != g_classes.end(); ++it) {
        FlexPropClassFormat *parentRecord = it->second;
        if (parentRecord->parent) {
            parentRecord->parent = reinterpret_cast<FlexPropClassFormat *>(
                g_pStringTable->LookupString(reinterpret_cast<int>(parentRecord->parent)));
            _STL::map<_STL::string, FlexPropClassFormat *>::iterator parent =
                g_classes.find(reinterpret_cast<char *>(parentRecord->parent));
            parentRecord->parent = parent->second;
        }
    }
}

void FlexPropDatabase::UnloadClasses() {
    g_classes.clear();
}

void FlexPropDatabase::LoadProperties(void *base, void *buffer, int count) {
    _STL::map<_STL::string, FlexPropClassFormat *>::iterator classIt;
    _STL::map<_STL::string, FlexPropFormat *>::iterator propIt;
    char *cursor = static_cast<char *>(buffer);
    for (int i = 0; i < count; ++i) {
        FlexPropFormat *record = reinterpret_cast<FlexPropFormat *>(cursor);
        ChangeEndian(record->name);
        ChangeEndian(record->description);
        ChangeEndian(record->recordSize);
        for (unsigned int j = 0; j < 12; ++j) {
            ChangeEndian(record->transform[j]);
        }
        int *word = record->fields;
        int *end = reinterpret_cast<int *>(
            reinterpret_cast<char *>(record) + record->recordSize);
        for (; word != end; ++word) {
            ChangeEndian(*word);
        }
        record->name = g_pStringTable->LookupString(reinterpret_cast<int>(record->name));
        classIt = g_classes.find(
            g_pStringTable->LookupString(reinterpret_cast<int>(record->description)));
        record->description = classIt->second;
        propIt = g_properties_map.find(record->name);
        g_properties_map[record->name] = record;
        g_properties.push_back(record);
        FlexPropClassFormat *description = record->description;
        while (description) {
            for (int j = 0; j < description->count; ++j) {
                FlexPropField *field = &description->fields[j];
                if (field->type == 6) {
                    int &value = *reinterpret_cast<int *>(
                        reinterpret_cast<char *>(record->fields) + field->offset);
                    value += reinterpret_cast<int>(base);
                }
            }
            description = description->parent;
        }
        cursor += record->recordSize;
    }
    Rewind();
}

void FlexPropDatabase::UnloadProperties() {
    g_properties.clear();
    g_properties.~vector();
    new (&g_properties) _STL::vector<FlexPropFormat *>;
    g_properties_map.clear();
    g_properties_iterator = g_properties.end();
}

void FlexPropDatabase::Rewind() {
    g_properties_iterator = g_properties.begin();
}

int FlexPropDatabase::GetNumProperties() {
    return g_properties.size();
}

void FlexPropDatabase::GetPropertyByIndex(int index, FlexProp &out) {
    out.format = g_properties[index];
}

static int field_key_compare(const void *a, const void *b) {
    int x = *static_cast<const int *>(a), y = *static_cast<const int *>(b);
    if (x < y)
        return -1;
    return x > y;
}

FlexPropField *FlexPropFormat::GetField(int key) {
    FlexPropClassFormat *d = description;
    FlexPropField query; // Only the key is read by the comparator.
    query.crc = key;
    FlexPropField *result;
    do {
        result = static_cast<FlexPropField *>(bsearch(&query, d->fields, d->count, 12, field_key_compare));
        if (result)
            break;
        if (!d->parent)
            break;
        d = d->parent;
    } while (1);
    return result;
}

void *FlexProp::GetDataPtr(int key) const {
    FlexPropFormat *f = format;
    FlexPropField *field = f->GetField(key);
    if (field)
        return reinterpret_cast<char *>(f) + 60 + field->offset;
    else
        return 0;
}

int FlexProp::GetFieldOffset(int key) const {
    FlexPropField *field = format->GetField(key);
    return field ? field->offset : -1;
}

void *FlexProp::GetData(int offset) const { return reinterpret_cast<char *>(format) + 60 + offset; }

bool FlexProp::IsFieldValid(const char *key) const { return IsFieldValid(GetStringCRC(key)); }

int FlexProp::GetInt(const char *key) const { return GetInt(GetStringCRC(key)); }

int FlexProp::GetEnum(const char *key) const { return GetEnum(GetStringCRC(key)); }

float FlexProp::GetFloat(const char *key) const { return GetFloat(GetStringCRC(key)); }

const char *FlexProp::GetString(const char *key) const { return GetString(GetStringCRC(key)); }

bool FlexProp::GetBool(const char *key) const { return GetBool(GetStringCRC(key)); }

FlexPropList *FlexProp::GetList(const char *key) const { return GetList(GetStringCRC(key)); }

bool FlexProp::IsFieldValid(int key) const { return format->GetField(key) != 0; }

int FlexProp::GetInt(int key) const {
    int *p = static_cast<int *>(GetDataPtr(key));
    if (p)
        return *p;
    else {
        DebugMsg("WARNING: Couldn't find flexprop int field %x\n", key);
        return 0;
    }
}

int FlexProp::GetEnum(int key) const {
    int *p = static_cast<int *>(GetDataPtr(key));
    if (p)
        return *p;
    else {
        DebugMsg("WARNING: Couldn't find flexprop enum field %x\n", key);
        return 0;
    }
}

float FlexProp::GetFloat(int key) const {
    float *p = static_cast<float *>(GetDataPtr(key));
    if (p)
        return *p;
    else {
        DebugMsg("WARNING: Couldn't find flexprop float field %x\n", key);
        return 0.0f;
    }
}

const char *FlexProp::GetString(int key) const {
    int *value = static_cast<int *>(GetDataPtr(key));
    if (value) {
        return g_pStringTable->LookupString(*value);
    } else {
        DebugMsg("WARNING: Couldn't find flexprop string field %x\n", key);
        return "";
    }
}

bool FlexProp::GetBool(int key) const {
    int *p = static_cast<int *>(GetDataPtr(key));
    if (p)
        return *p != 0;
    else {
        DebugMsg("WARNING: Couldn't find flexprop bool field %x\n", key);
        return false;
    }
}

FlexPropList *FlexProp::GetList(int key) const {
    static FlexPropList empty = {0};
    FlexPropList **p = static_cast<FlexPropList **>(GetDataPtr(key));
    if (p)
        return *p;
    else {
        DebugMsg("WARNING: Couldn't find flexprop list field %x\n", key);
        return &empty;
    }
}

void FlexProp::GetMatrix(CMatrix &result) const {
    FlexPropFormat *data = format;
    CVector3 right, front, up, position;
    CVector3 *r = &right, *u = &up, *p = &position, *f = &front;
    right.x = data->transform[0];
    right.y = data->transform[1];
    r->z = data->transform[2];
    front.x = data->transform[3];
    front.y = data->transform[4];
    front.z = data->transform[5];
    up.x = data->transform[6];
    up.y = data->transform[7];
    up.z = data->transform[8];
    position.x = data->transform[9];
    position.y = data->transform[10];
    position.z = data->transform[11];
    result.GetSlot(0);
    result.SetRight(*r);
    result.SetFront(*f);
    result.SetUp(*u);
    result.SetPos(*p);
}

void FlexProp::GetPosition(CVector3 &p) const {
    float *out = reinterpret_cast<float *>(&p);
    FlexPropFormat *f = format;
    out[0] = f->transform[9];
    out[1] = f->transform[10];
    out[2] = f->transform[11];
}

void FlexProp::SetPositionZ(float x) { format->transform[11] = x; }

int FlexProp::GetFieldType(const char *key) const { return GetFieldType(GetStringCRC(key)); }

int FlexProp::GetFieldType(int key) const {
    FlexPropField *field = format->GetField(key);
    if (field)
        return field->type;
    else
        return 0;
}

const char *FlexProp::GetClassName() const { return format->description->name; }

bool FlexProp::IsA(const char *name) const {
    FlexPropClassFormat *d = format->description;
    while (d) {
        if (strcmp(d->name, name) == 0)
            return true;
        d = d->parent;
    }
    return false;
}

StringTable *g_pStringTable = 0;

StringTable *StringTable::Create(char *base) {
    return ::new ("source/ai_script/flexprop.cpp:700") StringTableImpl(base);
}

StringTableImpl::StringTableImpl(char *base)
    : data(reinterpret_cast<StringTableData *>(base)) {
    ChangeEndian(data->count);
    for (int i = 0; i < data->count; ++i) {
        char *&entry = data->strings[i];
        ChangeEndian(entry);
        entry = base + reinterpret_cast<unsigned int>(entry);
    }
}

char *StringTableImpl::LookupString(int index) {
    if (!index)
        return 0;
    // The serialized buffer begins with a count before the pointer array.
    char *entry = (char *)data + index * sizeof(char *);
    return *(char **)(entry + sizeof(data->count));
}
