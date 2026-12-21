// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "GameSettings.h"
#include "SceneNode.h"
#include "AITargeting.h"

namespace GBALink {
    void Update();
}
extern int g_bInitialized;
void InitObjectList();

int mapDirection(const CVector3 &);
void ObjectList_SetCurrentGBAMap(int);
void AddObjectToList(int, int, int, int, int);
void CreateCommsDataFromObjectList(unsigned long *);
unsigned char *GBAComms_GetCommsBuffer();
struct PADStatus;
extern PADStatus pads[] asm("pads.6519");
extern "C" unsigned long PADRead(PADStatus *);
void GBAComms_Loop(PADStatus *);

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
    PADRead(pads);
    GBAComms_Loop(pads);
}
