// AI-assisted reconstruction from GR8E69. See docs/Frontend.md. The header name follows the source file's.
#ifndef GAME_FEPACKAGE_H
#define GAME_FEPACKAGE_H
#include "FEList.h"
#include "FERefList.h"
#include "FEObject.h"
#include "FEMsgTargetList.h"
#include "FEButtonMap.h"
#include "FEObjectCallback.h"
#include "FEHash.h"

class FEGroup;
class FEScript;
class FEMessageResponse;
class FEFindByHash : public FEObjectCallback {
  public:
    virtual ~FEFindByHash() {}
    unsigned long hash; // +0x4
    FEObject *found;    // +0x8
    FEFindByHash() {}
    virtual int Callback(FEObject *);
};

class FEFindByGUID : public FEObjectCallback {
  public:
    virtual ~FEFindByGUID() {}
    unsigned long guid; // +0x4
    FEObject *found;    // +0x8
    FEFindByGUID() {}
    virtual int Callback(FEObject *);
};

class PackageInitStateCB : public FEObjectCallback {
  public:
    virtual int Callback(FEObject *);
};

class FEPackage;
// 24 bytes each, per ResourceConnector.
struct FEResourceRequest {
    unsigned long id;       // +0x0
    char *name;             // +0x4; an offset into the names block in the file.
    unsigned long type;     // +0x8; 1 texture, 2 font, 3 model, 4 movie, 5 effect, by the loaders.
    unsigned long unknown_c; // +0xc
    void *handle; // +0x10; stored at +0x24 of the object.
    void *data;   // +0x14; stored at +0x28 of the object.
    unsigned char unknown_18[0x18 - 0x18];
};
class FEListBox;
class ResourceConnector : public FEObjectCallback {
  public:
    FEPackage *package;           // +0x4
    FEResourceRequest **requests; // +0x8
    virtual int Callback(FEObject *);
    void ConnectListBoxResources(FEListBox *);
};

class FEGameInterface;
class FEngine;
struct FELibraryReference {
    unsigned long id;  // +0x0
    long unknown_4;    // +0x4
    long unknown_8;    // +0x8
    FELibraryReference() : id(0), unknown_4(-1), unknown_8(0) {}
};
class FEPackage : public FENode {
  public:
    static unsigned long uHoldDirtyFlags;
    FEPackage();
    virtual ~FEPackage();
    FEMsgTargetList *GetMessageTargets(unsigned long);
    FEObject *FindObjectByName(const char *);
    FEObject *FindObjectByHash(unsigned long);
    FEObject *FindObjectByGUID(unsigned long);
    void SetFilename(const char *);
    void UpdateObject(FEObject *, long);
    void UpdateObjectTracks(FEObject *, FEScript *);
    void IssueScriptMessages(FEngine *, FEObject *, FEScript *, long, long);
    void UpdateGroup(FEGroup *, long);
    void Update(FEngine *, long);
    void SetCurrentButton(FEngine *, FEObject *, bool);
    int Startup(FEGameInterface *);
    void Shutdown(FEGameInterface *);
    FEMessageResponse *FindResponse(unsigned long);
    int ForAllChildren(FEGroup *, FEObjectCallback &);
    int ForAllObjects(FEObjectCallback &);
    void ConnectObjectResources();
    void SetNumLibraryRefs(unsigned long);
    const FELibraryReference *FindLibraryReference(unsigned long) const;
    int executing;                    // +0x14
    int unknown_18;                   // +0x18; UnloadPackage idles a package while it is set.
    int unknown_1c;                   // +0x1c; FEPackageReader::Load stores its last flag.
    int unknown_20;                   // +0x20
    union {
        int priority;
        int libraryUseCount; // The library loader uses this storage as a reference count.
    };                                // +0x24
    int controlMask;                  // +0x28
    int unknown_2c;                   // +0x2c
    FEngine *engine;                  // +0x30; set by Update.
    long lastDeltaTime;               // +0x34; set by Update.
    char *fileName;                   // +0x38
    const FEPackage *parent;          // +0x3c
    unsigned long unknown_40;         // +0x40
    FEMinList objectList;             // +0x44
    FEMinList responseList;           // +0x54
    unsigned long resourceCount;      // +0x64
    struct FEResourceRequest *resourceRequests; // +0x68
    unsigned long messageTargetCount; // +0x6c
    FEMsgTargetList *messageTargets;  // +0x70
    FEList referencedPackages;        // +0x74
    unsigned long libraryRefCount;    // +0x84
    FELibraryReference *libraryRefs;  // +0x88
    FEObject *currentButton;          // +0x8c
    FEButtonMap buttonMap;            // +0x90
    char *resourceNames;              // +0x98
    FEMinList pendingList;            // +0x9c; holds nodes the destructor frees with their string at +0x10.
    signed char groupId;              // +0xac
};

// Packages sorted by priority.
class FEPackageList : public FEMinList {
  public:
    void AddPackage(FEPackage *);
    FEPackage *FindPackage(const char *, unsigned char) const;
    FEPackage *FindPackage(unsigned char) const;
    int RemovePackage(FEPackage *);
    void ReplaceParentLinks(const FEPackage *, const FEPackage *);
};


inline int FEFindByHash::Callback(FEObject *object) {
    if (object->hash == hash) {
        found = object;
        return 0;
    }
    return 1;
}

inline int FEFindByGUID::Callback(FEObject *object) {
    if (object->guid == guid) {
        found = object;
        return 0;
    }
    return 1;
}
#endif
