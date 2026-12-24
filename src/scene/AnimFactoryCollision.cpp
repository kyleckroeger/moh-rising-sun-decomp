// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "profile.h"
#include "SerializeInput.h"
#include "CharacterCollisionData.h"
#include "AnimFactoryDefinition.h"
#include "GameSettings.h"

extern int g_bInMultiplayerMode;
void *TLT_LoadFromRepository(const char *, int *, bool *);

// The range map lives only for the in-place read. See StateLoad.cpp.
static inline CollisionData *ReadCollision(Serialize::In &stream) {
    CollisionData *data;
    {
        Serialize::In::Ranges ranges;
        stream.ranges = &ranges;
        data = (CollisionData *)stream.base;
        stream.start(data, CollisionData::size_of(data->count), 4);
        data->DoSerialize(stream);
        stream.finish(data);
        stream.ranges = 0;
    }
    return data;
}

// On a missing choice the original reads the table pointer again for the
// hard slot. Limit the qualified access to the difficulty lookup.
static inline const char *DifficultyName(TLTResourceEntry **const volatile &table, int index) {
    return (const char *)table[index]->value;
}

void CAnimObjectFactory::LoadCollisionData(LevelFileContentsStruct_ *level, CAnimObjDef *def, bool light) {
    int slot[3];
    if (light) {
        slot[0] = 5;
        slot[1] = 6;
        slot[2] = 4;
    } else {
        slot[0] = 12;
        slot[1] = 13;
        slot[2] = 11;
    }
    if (level->data[slot[2]]->value) {
        const char *name;
        if (!g_bInMultiplayerMode) {
            switch (g_GameSettings.Get_currentDifficulty()) {
            case 1:
                name = DifficultyName(level->data, slot[0]);
                break;
            case 2:
                name = DifficultyName(level->data, slot[1]);
                break;
            default:
                DebugMsg("Unknown difficulty level.  Assuming Level Hard\n");
            case 3:
                name = DifficultyName(level->data, slot[2]);
                break;
            }
            if (!name)
                name = (const char *)level->data[slot[2]]->value;
        } else {
            name = (const char *)level->data[slot[0]]->value;
        }
        int size;
        bool cached;
        char *bytes = (char *)TLT_LoadFromRepository(name, &size, &cached);
        if (!cached) {
            Serialize::In stream(bytes, size);
            bytes = (char *)ReadCollision(stream);
        }
        def->collision = (CollisionData *)bytes;
    } else {
        def->collision = 0;
    }
}
