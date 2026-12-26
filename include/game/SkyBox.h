#ifndef SKYBOX_H
#define SKYBOX_H
// A scoped view of the sky box, a single scene node holding one static mesh.
// Method names come from the original symbols; member names follow the code.
#include "CMatrix.h"
#include "ISceneNode.h"
#include "Screen.h"

#include "StaticMesh.h"

class CSkyBox : public ISceneNode {
public:
    virtual ~CSkyBox();
    void *operator new(unsigned int size);
    void operator delete(void *p);
    CSkyBox(CScreen &screen);
    static void InitClass();
    static void ShutdownClass();
    static CSkyBox *CreateInstance(CScreen &screen);
    static CSkyBox *GetInstance();
    static void DestroyInstance();
    virtual void BeginUpdate(float elapsed);
    virtual void Draw(CDrawContext &context);
    virtual int IsVisible(CDrawContext &context) const;
    virtual unsigned int IsDrawEnabled() const;

    CScreen *screen;
    int enabled;
    CStaticMesh mesh;
    unsigned char unknown_5c[4];
    CMatrix transform;

    static CSkyBox *mspSingleton;
    static int mspInitialized;
    static int msbAllocated;
};

#endif
