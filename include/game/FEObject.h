#ifndef GAME_FEOBJECT_H
#define GAME_FEOBJECT_H
// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#pragma interface
#include "FEMinList.h"

class FEWideString;
// Original enum tag; GetDataOffset and FETrackOffsets take the eleven values.
enum FEKeyTrack_Indices { FEKeyTrackIndex0 = 0 };
class FEScript;
class FEMessageResponse;
class FEObject;
class FEGameInterface;
// Called with an object that is being destroyed; slot one of its table.
class FEObjectDestructorCallback {
  public:
    virtual void ObjectDestroyed(FEObject *);
};

// Not an FENode: its name and hash are laid out differently.
class FEObject : public FEMinNode {
  public:
    static FEObjectDestructorCallback *pDestructorCallback;
    FEObject();
    FEObject(const FEObject &, bool);
    virtual ~FEObject();
    void SetName(const char *);
    virtual FEObject *Clone(bool);
    long GetDataOffset(FEKeyTrack_Indices);
    FEScript *FindScript(unsigned long) const;
    void SetCurrentScript(FEScript *);
    void SetupMoveToTracks();
    void SetPosition(const struct FEVector3 &, bool);
    void SetTrackValue(FEKeyTrack_Indices, const struct FEVector3 &, bool);
    void SetDataSize(unsigned long);
    FEMessageResponse *FindResponse(unsigned long) const;
    void SetScript(unsigned long, bool);
    void SetScript(FEScript *, bool);
    unsigned long guid;           // +0x0c
    unsigned long hash;           // +0x10
    char *name;                   // +0x14
    int type;                     // +0x18; 5 for a group, 2 for a string in SetGroupString.
    union {
        unsigned int flags;           // +0x1c, the object's flag word.
        struct {
            unsigned int unknownBits : 5;
            unsigned int disabled : 1;    // Set by DisableButton.
            unsigned int unknownBit6 : 3;
            unsigned int changed : 1;     // Set whenever text or script is replaced.
        };
    };
    unsigned short renderContext; // +0x20; the render context this object draws into.
    unsigned short resourceIndex; // +0x22; 0xffff when the object uses no resource.
    void *resourceData;           // +0x24
    void *resourceHandle;         // +0x28
    unsigned char *data;          // +0x2c
    unsigned long dataSize;       // +0x30
    FEMinList responseList;       // +0x34
    FEMinList scriptList;         // +0x44
    FEScript *currentScript;      // +0x54
};
#endif
