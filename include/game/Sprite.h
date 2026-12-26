// AI-assisted reconstruction from GR8E69; see docs/Rendering.md. The one definition of CSprite, a textured
// 2D quad loaded from a shape file. The methods, their parameters and both enum tags are from the symbol
// table; the constructor stores nine words. Enum members, field names and the header's name are inferred.
#ifndef GAME_SPRITE_H
#define GAME_SPRITE_H
class CColor;
class CScreen;
struct COORD2;
struct COORD4;
struct ShapeFile;
struct _spritepolyvert {
    float u, v, x, y, z;
    struct {
        unsigned char r, g, b, a;
    } color;
};
namespace EAGL {
class Colour;
class TAR;
}

extern "C" void *DWI_alloc(const char *, int, int);

class CSprite {
  public:
    enum ESpriteLoadType { SpriteLoadUnknown0 = 0, SpriteLoadUnknown1 = 1, SpriteLoadUnknown2 = 2 };
    enum EPolyPrimType { Triangles = 3, Strip = 4, Polygon = 5 };
    // The labelled allocation every "new CSprite" in the game goes through.
    static void *operator new(unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }
    static void InitClass(CScreen *);
    static void ShutdownClass();
    CSprite(ShapeFile *);
    CSprite(const char *, ESpriteLoadType);
    ~CSprite();
    void Init(ShapeFile *);
    COORD4 STQ(float, float) const;
    COORD4 STQ(const _spritepolyvert &) const;
    void Draw(float, float, CColor);
    void DrawQuad(COORD4 *, EAGL::Colour *, COORD2 *);
    void DrawQuadNoTex(COORD4 *, EAGL::Colour *);
    void DrawPoly(_spritepolyvert *, int, EPolyPrimType);
    static void DrawPolyNoTex(_spritepolyvert *, int, EPolyPrimType);
    float ScaleX(float x) const;
    float ScaleY(float y) const;

    ShapeFile *file;     // +0x00; null when the load failed.
    EAGL::TAR *texture;  // +0x04
    int width, height;   // +0x08
    float scaleX, scaleY; // +0x10; texture coordinates per unit, read by STQ.
    int ownsTexture;     // +0x18
    int scaleVertical;   // +0x1c; y is in the 2D layout's units and is mapped to the screen while set.
    int scaleHorizontal; // +0x20; the same for x.
};
typedef char CSpriteSizeCheck[sizeof(CSprite) == 36 ? 1 : -1];
#endif
