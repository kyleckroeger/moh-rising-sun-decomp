// AI-assisted reconstruction from GR8E69 GBALink.cpp. See docs/Frontend.md.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "Sphere.h"
#include "GameObjects.h"
#include "AITargeting.h"
#include "CVector3.h"
#include "GameSettings.h"
#include "SceneNode.h"

void InitObjectList();
void ObjectList_SetCurrentGBAMap(int);
void AddObjectToList(int, int, int, int, int);
void CreateCommsDataFromObjectList(unsigned long *);
struct PADStatus {
    unsigned char unknown_00[12];
};
extern "C" unsigned long PADRead(PADStatus *);
unsigned char *GBAComms_GetCommsBuffer();
void GBAComms_Loop(PADStatus *);
void GBAComms_Init();
extern "C" double acos(double);

static int g_bInitialized = 0;

namespace GBALink {
    void Init();
    void Update();
}
void GBALink::Init() {
    if (!g_bInitialized && !g_GameSettings.CurrentLevelIsShell()) {
        GBAComms_Init();
        InitObjectList();
        g_bInitialized = 1;
    }
}

static inline CVector3 &Cross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    out.x = r.x;
    out.y = r.y;
    out.z = r.z;
    return out;
}
static int mapDirection(const CVector3 &forward) {
    float angle = acos(forward.y);
    static CVector3 yaxis(0.0f, 1.0f, 0.0f);
    static float kPI = 3.1415927f;
    CVector3 cross;
    const CVector3 &side = Cross(cross, forward, yaxis);
    if (!(side.z >= 0.0f))
        angle = 2 * kPI - angle;
    angle += kPI * 0.125f;
    if (!(angle <= 2 * kPI)) {
        do {
            angle -= 2 * kPI;
        } while (angle > 2 * kPI);
    }
    return (int)(angle / (kPI * 0.25f));
}

struct SceneNodeLink {
    unsigned char unknown00[28];
    ISceneNode *next;
};
inline bool operator!=(const CScene::NodeIterator &a, CScene::NodeIterator b) { return a.node != b.node; }
inline void Next(CScene::NodeIterator &it) { it.node = ((SceneNodeLink *)it.node)->next; }
struct GbaMapArea {
    float minX, minY, maxX, maxY;
    GbaMapArea() : minX(0), minY(0), maxX(0), maxY(0) {}
    void Set(const CVector3 &pos, float x, float y) {
        minX = pos.x - x;
        maxX = pos.x + x;
        minY = pos.y - y;
        maxY = pos.y + y;
    }
    bool Contains(const CVector3 &p) const {
        bool inside = false;
        if (!(p.x < minX) && !(p.x > maxX) && !(p.y < minY))
            inside = p.y <= maxY;
        return inside;
    }
};
// Only the word used as the map icon is identified here.
struct GbaStaticView {
    unsigned char unknown[0x2f0];
    int icon;
};
void GBALink::Update() {
    if (!g_bInitialized)
        return;
    int map = -1;
    if (g_GameSettings.profile->saveData.mission == 1)
        map = g_GameSettings.profile->saveData.level - 1;
    if ((unsigned int)map > 10)
        return;

    InitObjectList();
    ObjectList_SetCurrentGBAMap(map);
    GbaMapArea areas[4];
    int count = 0;
    int players = g_scene.playerCount;
    for (int i = 0; i < players && count != 64; ++i) {
        ISceneNode *player = (ISceneNode *)g_scene.GetPlayer(i);
        CVector3 pos, forward;
        player->GetPosition(pos);
        player->GetForward(forward);
        int dir = mapDirection(forward);
        const float halfHeight = 240.0f;
        const float halfWidth = 160.0f;
        areas[i].Set(pos, halfWidth, halfHeight);
        AddObjectToList(count++, 1, (short)(pos.x * 8), (short)(pos.y * 8), dir);
    }

    CScene::NodeIterator it = g_scene.GetNodesBegin();
    CScene::NodeIterator end = g_scene.GetNodesEnd();
    for (; it != end; Next(it)) {
        if (count == 64)
            break;
        CVector3 pos, forward;
        it.node->GetPosition(pos);
        it.node->GetForward(forward);
        int dir = mapDirection(forward);
        bool skip = true;
        for (int i = 0; i < players; ++i) {
            if (areas[i].Contains(pos)) {
                skip = false;
                break;
            }
        }
        if (skip)
            continue;
        int x = (short)(pos.x * 8);
        int y = (short)(pos.y * 8);
        if (it.node->AsSoldierObject()) {
            if (((ISceneNode *)it.node->AsSoldierObject())->GetAIObject()->team != 1)
                AddObjectToList(count, 13, x, y, dir);
            else
                AddObjectToList(count, 12, x, y, dir);
            ++count;
        } else if (it.node->AsStaticObject()) {
            int icon = ((GbaStaticView *)it.node->AsStaticObject())->icon;
            if (icon > 0) {
                AddObjectToList(count, icon, x, y, dir);
                ++count;
            }
        }
    }
    CreateCommsDataFromObjectList((unsigned long *)GBAComms_GetCommsBuffer());
    static PADStatus pads[4];
    PADRead(pads);
    GBAComms_Loop(pads);
}
