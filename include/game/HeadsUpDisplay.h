#ifndef GAME_HEADSUPDISPLAY_H
#define GAME_HEADSUPDISPLAY_H
// A scoped view of the heads-up display for state updates and drawing. Names of the class, methods
// and the InterfaceState enum come from the symbol table; member names are inferred from use.
#include "Color.h"
#include "SceneNode.h"
class CSprite;
class CWeapon;
enum _LetterboxTransitionStyle { LetterboxTransitionStyleUnknown = 0 }; // Original tag; members unknown.
enum InterfaceState { InterfaceStateUnknown = 0, InterfaceStateOn = 1 };

class CFont;
class CHeadsUpDisplay {
public:
    CHeadsUpDisplay();
    ~CHeadsUpDisplay();
    void Init();
    void Draw(float);
    void DrawCompass();
    void DrawHitStatus();
    void DrawRadar();
    void DrawTimeRemaining();
    void DrawTargetName(float);
    void DrawBulletStats();
    void DrawFragCount(bool, bool);
    static void Shutdown();
    void GetBulletStatsRightBottom(float &, float &);
    void GetCompassPosition(float &, float &, float);
    void DrawWeaponName(const char *);
    void UpdateCompassRotation(CPlayerObject *, float);
    void Reset();
    void UpdateHitStatus(float elapsed);
    void ChangeHitStatus(unsigned int direction);
    void SetCompassState(InterfaceState state);
    void SetAmmoState(InterfaceState state);
    void AddHitDirection(unsigned int direction);
    void SetTarget(const char *name);
    void DrawViewportEdge();
    void Update(float);
    void UpdateCompass(float);
    void UpdateWeaponName(float);
    void UpdateAmmo(float);
    void LetterboxTransition(float, _LetterboxTransitionStyle);
    void DrawSprite(float, float, float, float, CSprite &, CColor, bool, float);
    // A blip of the radar.
    struct RadarObject {
        CVector3 position;
        unsigned char team; // +0x10
        unsigned char unknown11[15];
    };
    static RadarObject radarObjects[8];
    static CSprite *healthSprite;
    static CSprite *compassSprite;
    static CSprite *compassEdgeSprite;
    static CSprite *hitMeterSprite;
    static CSprite *blackSprite;
    static CSprite *dotSprite;
    static CSprite *greySprite;
    static CSprite *starSprite;
    static CSprite *circleSprite;
    static CFont *bulletText;
    static int bulletTextCount;

    struct SRect {
        SRect() : w(1.0f) {}
        void Set(float a, float b, float c) { x = a; y = b; z = c; }
        SRect(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
        float x, y, z, w;
    };
    unsigned char unknown000[0x10];
    SRect rect10;                // +0x10
    unsigned char unknown020[0x7ac - 0x20];
    unsigned int unknown7ac;     // +0x7ac; the constructor clears the top four bits.
    float hitStatus[4];          // +0x7b0
    float unknown7c0;
    float unknown7c4;            // +0x7c4
    float unknown7c8;
    float unknown7cc;
    float unknown7d0;
    float unknown7d4;
    float unknown7d8;
    InterfaceState compassState; // +0x7dc
    InterfaceState ammoState;    // +0x7e0
    float compassTime;           // +0x7e4
    float ammoTime;              // +0x7e8
    float unknown7ec;            // +0x7ec
    float targetTime;            // +0x7f0
    char targetName[11];         // +0x7f4
    unsigned char unknown7ff;
    float pulsePhase;            // +0x800; advances each update and wraps at two pi.
    float unknown804;            // +0x804
    int hudOption;               // +0x808; set from the profile's hudOption.
    float unknown80c;            // +0x80c
    float compassVelocity;       // +0x810
    float compassAngle;          // +0x814
    int letterboxState;          // +0x818
    int letterboxStyle;          // +0x81c; a _LetterboxTransitionStyle.
    float letterboxPosition;     // +0x820
    float letterboxRate;         // +0x824
    int lastReserveAmmo;         // +0x828
    int lastClipAmmo;            // +0x82c
    int lastGrenades;            // +0x830
    CWeapon *lastWeapon;         // +0x834
    float lastHealth;            // +0x838; first word of the player's script data. Name inferred.
    int unknown83c;
    CPlayerObject *player;    // +0x840
    float minutesRemaining;       // +0x844
    float compassScale;           // +0x848
    float ammoScale;              // +0x84c
    float timerScale;             // +0x850
};
#endif
