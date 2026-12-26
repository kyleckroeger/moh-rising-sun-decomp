// Animated textures. Class, method and static names come from the symbol table; member names are inferred from
// use. See docs/research/broad-source-sweep.md and docs/research/level-setup.md.
#ifndef GAME_ANIM_SHAPE_H
#define GAME_ANIM_SHAPE_H
class SHAPE;
struct ShapeFile;
namespace EAGL {
class TAR;
}
// Read <map> and <vector> first for the real containers. Files that never play a texture did not have them, and
// including them here would change those files' string pools; they see the list of TARs as a view.
#if defined(_STLP_MAP) && defined(_STLP_VECTOR)
#define GAME_ANIM_SHAPE_CONTAINERS
#endif
class AnimShape {
  public:
    enum EState {
        StateDefault = '-',
        StateL = 'L',
        Statel = 'l',
        StateO = 'O',
        Stateo = 'o',
        StateP = 'P',
        Statep = 'p'
    };
    char name[5];
    unsigned char state, compressed, dirty;
    int crc;
    int updateFrame;
    int frameCount;
    float frameRate, frame;
    SHAPE *boundShape, *pendingShape;
    ShapeFile *shapeFile;
#ifdef GAME_ANIM_SHAPE_CONTAINERS
    _STL::vector<EAGL::TAR *> tars;
#else
    struct TARListView {
        EAGL::TAR **begin, **end;
        unsigned char unknown08[4];
        EAGL::TAR **capacity;
    } tars;
#endif
    AnimShape *next;
    static AnimShape *ms_pShapes;
#ifdef GAME_ANIM_SHAPE_CONTAINERS
    // How a level's script asks for one texture to play. Kept by the CRC in the shape's name.
    struct InitParams {
        int state;
        float frameRate;
    };
    static _STL::map<int, InitParams> ms_initMap;
    AnimShape() {}
    AnimShape &operator=(const AnimShape &);
    void Init(ShapeFile &);
    void UnRegisterTAR(EAGL::TAR &);
#endif
    static AnimShape *FindFromCRC(int);
    static void SetStateByCRC(int, EState);
    static void InitByCRC(int, EState, float);
    static void ResetByCRC(int);
    static void AdvanceByCRC(int);
    static void SetFrameByCRC(int, float);
    static void SetFrameRateByCRC(int, float);
    AnimShape(ShapeFile &);
    AnimShape(const AnimShape &);
    ~AnimShape();
    void RegisterTAR(EAGL::TAR &);
    void AddToGlobalList();
    void RemoveFromGlobalList();
    void Decompress(int);
    void Update(float);
    void AdvanceFrames(float);
    void SetFrame(float);
    void StepToNextFrame();
#ifdef GAME_WHOLE_FILE
    void StepToPreviousFrame(); // Stand-in; see anim_texture.cpp.
#endif
    void RebindTARs();
};
#endif
