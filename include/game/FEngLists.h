// FEng list and node classes; see docs/Frontend.md. Class tags and methods are from symbols;
// member names describe what the code does with them.
#ifndef GAME_FENG_LISTS_H
#define GAME_FENG_LISTS_H
#pragma interface

#include "FEMinNode.h"

class FENode : public FEMinNode {
  public:
    char *name;         // +0xc
    unsigned long hash; // +0x10
    FENode();
    virtual ~FENode();
    int SetName(const char *);
};

#include "FEMinList.h"

class FEList : public FEMinList {
  public:
    virtual ~FEList();
    FENode *FindNode(const char *, FENode *) const;
    FENode *FindNode(const char *) const;
};

// A list that can instead refer to another list's nodes.
#include "FERefList.h"

#include "FEObject.h"
#include "FEGroup.h"


// A growable array of the objects that receive one message.
class FEMsgTargetList {
  public:
    unsigned long message;   // +0x0
    unsigned long allocated; // +0x4
    unsigned long count;     // +0x8
    FEObject **targets;      // +0xc
    FEMsgTargetList() : message(0), allocated(0), count(0), targets(0) {}
    ~FEMsgTargetList() { delete[] targets; }
    void Allocate(unsigned long);
    void AppendTarget(FEObject *);
};

// Called for each object by FEPackage::ForAllObjects; a zero result stops the walk.
class FEObjectCallback {
  public:
    FEObjectCallback() {}
    virtual ~FEObjectCallback() {}
    virtual int Callback(FEObject *) = 0;
};

class FEFindByHash : public FEObjectCallback {
  public:
    virtual ~FEFindByHash();
    unsigned long hash; // +0x4
    FEObject *found;    // +0x8
    FEFindByHash() {}
    virtual int Callback(FEObject *);
};

class FEFindByGUID : public FEObjectCallback {
  public:
    virtual ~FEFindByGUID();
    unsigned long guid; // +0x4
    FEObject *found;    // +0x8
    FEFindByGUID() {}
    virtual int Callback(FEObject *);
};

class PackageInitStateCB : public FEObjectCallback {
  public:
    virtual ~PackageInitStateCB();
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
    virtual ~ResourceConnector();
    FEPackage *package;           // +0x4
    FEResourceRequest **requests; // +0x8
    ResourceConnector() {}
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
// The package's button table.
// Symbol-backed enum tag; the individual mask values are still unnamed.
enum FEButtonWrapMode { FEButtonWrapNone = 0 };
struct FEVector2;
class FEButtonMap {
  public:
    FEObject **buttons;   // +0x0
    unsigned long count;  // +0x4
    FEButtonMap() : buttons(0), count(0) {}
    ~FEButtonMap() { delete[] buttons; }
    FEObject *GetButtonFrom(FEObject *, long, FEGameInterface *, FEButtonWrapMode);
    void ComputeButtonLocation(FEObject *, FEGameInterface *, FEVector2 &);
    void SetCount(unsigned long);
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

unsigned int FEHashUpper(const char *);
int FEStricmp(const char *, const char *);

#include "FEObjectCallbacks.h"
#include "FEListInline.h"
#endif
