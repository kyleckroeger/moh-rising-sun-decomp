// AI-assisted reconstruction from GR8E69 mohlua.cpp: the Lua state that runs the animated objects' state scripts, and the
// functions those scripts call. Names come from the symbol table.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "SceneObjects.h"
#include "ScriptRuntime.h"
#include "ScriptSystem.h"
#include "ScriptTimers.h"
#include "BSGameObject.h"

struct lua_State;
typedef int (*lua_CFunction)(lua_State *);
extern "C" {
lua_State *lua_open(int);
void lua_close(lua_State *);
int lua_gettop(lua_State *);
int lua_isnumber(lua_State *, int);
int lua_isstring(lua_State *, int);
double lua_tonumber(lua_State *, int);
const char *lua_tostring(lua_State *, int);
void lua_pushnumber(lua_State *, double);
void lua_pushcclosure(lua_State *, lua_CFunction, int);
void lua_setglobal(lua_State *, const char *);
void lua_mathlibopen(lua_State *);
int lua_dobuffer(lua_State *, const char *, unsigned int, const char *);
void lua_setgcthreshold(lua_State *, int);
void lua_error(lua_State *, const char *);
}
void DebugMsg(const char *, ...);
lua_State *LUAGetState();
CAnimObject *LUAGetCurrentObject();
static int LUAGetWeaponType(lua_State *);
static int LUAGetPosture(lua_State *);
static int LUAGetBulletType(lua_State *);
static int LUAGetHitLocation(lua_State *);
static int LUAGetHitIntensity(lua_State *);
static int LUAGetStateVariable(lua_State *);
static int LUAStartScriptDeath(lua_State *);
static int LUABeginHurtling(lua_State *);

lua_State *g_state;
static int g_choice = 0;
static CAnimObject *g_lua_object = 0;

static int SetStateChoice(lua_State *L) {
    if (lua_gettop(L) != 1 || !lua_isnumber(L, 1))
        lua_error(L, "Incorrect argument to function 'SetStateChoice'");
    g_choice = (int)lua_tonumber(L, 1);
    return 0;
}

void LUAInit() {
    g_state = lua_open(0);
    lua_pushcclosure(g_state, SetStateChoice, 0);
    lua_setglobal(g_state, "SetStateChoice");
    lua_mathlibopen(g_state);
    lua_pushcclosure(LUAGetState(), LUAGetWeaponType, 0);
    lua_setglobal(LUAGetState(), "GetWeaponType");
    lua_pushcclosure(LUAGetState(), LUAGetPosture, 0);
    lua_setglobal(LUAGetState(), "GetPosture");
    lua_pushcclosure(LUAGetState(), LUAGetBulletType, 0);
    lua_setglobal(LUAGetState(), "GetBulletType");
    lua_pushcclosure(LUAGetState(), LUAGetHitLocation, 0);
    lua_setglobal(LUAGetState(), "GetHitLocation");
    lua_pushcclosure(LUAGetState(), LUAGetHitIntensity, 0);
    lua_setglobal(LUAGetState(), "GetHitIntensity");
    lua_pushcclosure(LUAGetState(), LUAGetStateVariable, 0);
    lua_setglobal(LUAGetState(), "GetStateVariable");
    lua_pushcclosure(LUAGetState(), LUAStartScriptDeath, 0);
    lua_setglobal(LUAGetState(), "StartScriptDeath");
    lua_pushcclosure(LUAGetState(), LUABeginHurtling, 0);
    lua_setglobal(LUAGetState(), "BeginHurtling");
}

void LUAShutdown() {
    lua_close(g_state);
    g_state = 0;
}

int LUAEvaluateState(void *object, const char *buffer, int size, const char *name) {
    g_lua_object = (CAnimObject *)object;
    g_choice = 0;
    if (lua_dobuffer(g_state, buffer, size, name))
        DebugMsg("\n!!! The previous error was reported by the LUA subsystem !!!\n\n");
    lua_setgcthreshold(g_state, 0);
    return g_choice;
}

lua_State *LUAGetState() { return g_state; }

CAnimObject *LUAGetCurrentObject() { return g_lua_object; }

// The scripted object's data, as the state scripts' queries read it; member names are inferred from what they return.
struct LuaObjectScriptData {
    unsigned char unknown00[140];
    int hitIntensity; // +0x8c
    unsigned char unknown90[4];
    int bulletType;   // +0x94
    int hitLocation;  // +0x98
    int posture;      // +0x9c
};
static inline LuaObjectScriptData *CurrentScriptData() {
    BSObject *script = (BSObject *)((ISceneNode *)LUAGetCurrentObject())->GetScriptObject();
    return (LuaObjectScriptData *)script->gameObject->GetScriptData();
}
static int LUAGetWeaponType(lua_State *L) {
    if (lua_gettop(L) != 0)
        lua_error(L, "Incorrect argument to function 'GetWeaponType'");
    int type;
    switch (((CSoldierObject *)LUAGetCurrentObject())->GetCurrentWeaponType()) {
    default:
        type = 0;
        break;
    case 1:
        type = 1;
        break;
    case 2:
    case 3:
        type = 2;
        break;
    case 5:
        type = 3;
        break;
    case 6:
        type = 4;
        break;
    }
    lua_pushnumber(L, type);
    return 1;
}

static int LUAGetPosture(lua_State *L) {
    if (lua_gettop(L) != 0)
        lua_error(L, "Incorrect argument to function 'GetPosture'");
    lua_pushnumber(L, CurrentScriptData()->posture);
    return 1;
}

static int LUAGetBulletType(lua_State *L) {
    if (lua_gettop(L) != 0)
        lua_error(L, "Incorrect argument to function 'GetBulletType'");
    int type;
    switch (CurrentScriptData()->bulletType) {
    case 2:
    case 6:
    case 18:
    case 19:
    case 20:
        type = 1;
        break;
    case 3:
    case 24:
        type = 2;
        break;
    default:
        type = 0;
        break;
    }
    lua_pushnumber(L, type);
    return 1;
}

static int LUAGetHitLocation(lua_State *L) {
    if (lua_gettop(L) != 0)
        lua_error(L, "Incorrect argument to function 'GetHitLocation'");
    lua_pushnumber(L, CurrentScriptData()->hitLocation);
    return 1;
}

static int LUAGetHitIntensity(lua_State *L) {
    if (lua_gettop(L) != 0)
        lua_error(L, "Incorrect argument to function 'GetHitIntensity'");
    lua_pushnumber(L, CurrentScriptData()->hitIntensity);
    return 1;
}

// The object's second table, at +0x38; the symbol table names the slots.
class AnimObjectChoreographerClient {
  public:
    virtual void MoveTo();
    virtual void GetSkeleton();
    virtual void GetPosition();
    virtual void GetRotation();
    virtual void SetPosition();
    virtual void SetRotation();
    virtual void StartAnimCallback();
    virtual void UpdateAnimCallback();
    virtual float GetValue(const char *);
};
static int LUAGetStateVariable(lua_State *L) {
    if (lua_gettop(L) != 1)
        lua_error(L, "Incorrect argument to function 'GetStateVariable'");
    if (!lua_isstring(L, 1))
        lua_error(L, "Parameter passed to 'GetStateVariable' should be string");
    CAnimObject *object = LUAGetCurrentObject();
    const char *name = lua_tostring(L, 1);
    lua_pushnumber(L, ((AnimObjectChoreographerClient *)((char *)object + 0x38))->GetValue(name));
    return 1;
}

// The event numbers' meanings are not established here.
static int LUAStartScriptDeath(lua_State *L) {
    if (lua_gettop(L) != 1)
        lua_error(L, "Incorrect argument to function 'StartScriptDeath'");
    if (!lua_isstring(L, 1))
        lua_error(L, "Parameter passed to 'StartScriptDeath' should be string");
    ISceneNode *object = (ISceneNode *)LUAGetCurrentObject();
    BSObject *script;
    CreateBSObject(lua_tostring(L, 1), &script, 0, 0, 0);
    BSObjectTriggerEvent((BSObject *)object->GetScriptObject(), 336, 0, script, 1);
    BSObjectTriggerEvent(script, 41, 0, 0, 1);
    BSObjectTriggerEvent(script, 269, (void *)object->GetScriptObject(), (BSObject *)object->GetScriptObject(), 0);
    return 0;
}

// Reports StartScriptDeath's message, as the original does.
static int LUABeginHurtling(lua_State *L) {
    if (lua_gettop(L) != 0)
        lua_error(L, "Incorrect argument to function 'StartScriptDeath'");
    LUAGetCurrentObject()->BeginHurtling();
    return 0;
}
