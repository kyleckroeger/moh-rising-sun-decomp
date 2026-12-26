// AI-assisted reconstruction from GR8E69; see docs/Script.md.
#ifndef GAME_MESSAGE_EVENT_RECORD_H
#define GAME_MESSAGE_EVENT_RECORD_H
struct BSObject;
// Message registration/removal independently establish these fields; names are
// descriptive. The final two bytes remain opaque and are not initialized there.
struct BSMessageToEventRecord {
    BSObject *object;
    unsigned short event;
    unsigned char unknown06[2];
};
typedef char MessageRecordStorage[sizeof(BSMessageToEventRecord) == 8 ? 1 : -1];
#endif
