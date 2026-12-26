// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#ifndef GAME_RCMP_SUBTITLE_H
#define GAME_RCMP_SUBTITLE_H
#include "Rcmp.h"

namespace EAGL { class TAR; class DrawTextured; }
struct FONT;

void WordWrapString(FONT *, float, char *, char **, bool *);
void WordWrapString(FONT *, float, unsigned short *, unsigned short **, bool *);

namespace RCMP {
class AV_SUBTITLE {
  public:
    enum JUSTIFY_ENUM { JUSTIFY_UNKNOWN };
    AV_SUBTITLE();
    void SetPosX(int);
    void SetPosY(int);
    void SetWidth(unsigned int);
    void SetHeight(unsigned int);
    void SetStrID(unsigned int);
    void SetFrameNumber(unsigned int);
    void SetJustifyX(JUSTIFY_ENUM);
    void SetJustifyY(JUSTIFY_ENUM);
    void SetShapeIndex(unsigned int);
    void SetA(unsigned int);
    void SetR(unsigned int);
    void SetG(unsigned int);
    void SetB(unsigned int);
    int posX;
    int posY;
    unsigned int width;
    unsigned int height;
    unsigned int strID;       // +0x10
    unsigned int frameNumber; // +0x14
    JUSTIFY_ENUM justifyX;    // +0x18
    JUSTIFY_ENUM justifyY;    // +0x1c
    unsigned int shapeIndex;  // +0x20
    unsigned char a, r, g, b; // +0x24
    EAGL::TAR *texture;       // +0x28
    void *source;             // +0x2c, borrowed locale text
    void *wrapped;            // +0x30

    ~AV_SUBTITLE() {}
    static void *operator new[](unsigned int size) { return rcmp_sys.Allocate("", size); }
    static void operator delete[](void *p) { rcmp_sys.release(p); }
};

class AV_SUBTITLE_ARRAY {
  public:
    AV_SUBTITLE *subtitles;
    unsigned int count; // +0x04
    AV_SUBTITLE_ARRAY();
    ~AV_SUBTITLE_ARRAY();
    void Init(void *, unsigned int);
    AV_SUBTITLE *GetSubtitle(unsigned int);
    AV_SUBTITLE *FindSubtitle(unsigned int);
    unsigned int GetNumberOfSubtitle();
    static void operator delete(void *p) { rcmp_sys.release(p); }
};

struct ShapeTable {
    unsigned char unknown00[8];
    int count; // +0x08
    int unknown0c;
    struct Entry {
        int unknown00;
        int offset;
    } entries[1]; // +0x10; each shape's offset from the table.
};
class VD_SUBTITLE {
  public:
    VD_SUBTITLE();
    ~VD_SUBTITLE();
    void Draw(EAGL::DrawTextured *, AV_SUBTITLE *);
    void DeleteTars();
    void CreateTars();
    void DeleteWrappedStrings();
    void CreateWrappedStrings();
    void Init(void *, bool, FONT *, void *, AV_SUBTITLE_ARRAY *);
    void GetPos(float *, float *);
    void SetScale(float, float);
    void GetScale(float *, float *);
    float x, y;
    float scaleX, scaleY;     // +0x08
    void *data;               // +0x10
    FONT *font;               // +0x14
    ShapeTable *shapes;       // +0x18
    AV_SUBTITLE_ARRAY *array; // +0x1c
    EAGL::TAR **tars;         // +0x20
    unsigned int tarCount;    // +0x24
    bool wideText;              // +0x28
};
} // namespace RCMP
#endif
