// CSprite's constructors and destructor. Member names follow what the code does with them.
#include "Sprite.h"
struct ShapeFile;
namespace EAGL { class TAR { public: ~TAR(); }; }

void *TLT_LoadFileFromLevelBigFile(const char *, int *);
void *TLT_LoadFileNormal(const char *, int *, int);
void TLT_CloseFile(void *);
void DebugMsg(const char *, ...);

CSprite::CSprite(ShapeFile *shape) {
    Init(shape);
}

CSprite::CSprite(const char *name, ESpriteLoadType type) {
    file = 0;
    texture = 0;
    scaleVertical = 0;
    scaleHorizontal = 0;
    if (name) {
        int size;
        void *loaded;
        switch (type) {
        case 1:
        default:
            loaded = TLT_LoadFileFromLevelBigFile(name, &size);
            break;
        case 2:
            loaded = TLT_LoadFileNormal(name, &size, 0);
            break;
        }
        if (!loaded) {
            DebugMsg("CSprite::CSprite(%s):  TLT_LoadFile... FAILED!!!\n", name);
        } else {
            texture = 0;
            file = (ShapeFile *)loaded;
            Init((ShapeFile *)loaded);
        }
    }
}

CSprite::~CSprite() {
    if (file) {
        TLT_CloseFile(file);
        file = 0;
    }
    if (ownsTexture && texture)
        delete texture;
}
