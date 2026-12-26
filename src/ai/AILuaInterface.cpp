// AI-assisted reconstruction from GR8E69. See docs/research/ai-sight.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "AITargeting.h"
#include "SceneObjects.h"

struct lua_State;
typedef int (*lua_CFunction)(lua_State *);
extern "C" int lua_gettop(lua_State *);
extern "C" void lua_error(lua_State *, const char *);
extern "C" void lua_pushcclosure(lua_State *, lua_CFunction, int);
extern "C" void lua_setglobal(lua_State *, const char *);
CAnimObject *LUAGetCurrentObject();
lua_State *LUAGetState();

int LUAAIBeginAim(lua_State *state) {
    if (lua_gettop(state) != 0)
        lua_error(state, "Incorrect argument to function 'AIBeginAim'");
    ISceneNode *object = (ISceneNode *)LUAGetCurrentObject();
    if (object)
        object->GetAIObject()->statusFlags |= 2;
    return 0;
}

int LUAAIActivateAim(lua_State *state) {
    if (lua_gettop(state) != 0)
        lua_error(state, "Incorrect argument to function 'AIActivateAim'");
    CSoldierObject *soldier = (CSoldierObject *)LUAGetCurrentObject();
    if (soldier) {
        ((ISceneNode *)soldier)->GetAIObject()->statusFlags |= 2;
        if (soldier->GetCurrentWeaponType() == 1)
            soldier->EnablePropAimModifier(true);
        else
            ((CAnimObjectInterface *)soldier)->EnableAimModifier(true);
    }
    return 0;
}

int LUAAIStopAim(lua_State *state) {
    if (lua_gettop(state) != 0)
        lua_error(state, "Incorrect argument to function 'AIStopAim'");
    CSoldierObject *soldier = (CSoldierObject *)LUAGetCurrentObject();
    if (soldier) {
        soldier->EnablePropAimModifier(false);
        ((CAnimObjectInterface *)soldier)->EnableAimModifier(false);
    }
    return 0;
}

void InitAILuaInterface() {
    lua_pushcclosure(LUAGetState(), LUAAIBeginAim, 0);
    lua_setglobal(LUAGetState(), "AIBeginAim");
    lua_pushcclosure(LUAGetState(), LUAAIActivateAim, 0);
    lua_setglobal(LUAGetState(), "AIActivateAim");
    lua_pushcclosure(LUAGetState(), LUAAIStopAim, 0);
    lua_setglobal(LUAGetState(), "AIStopAim");
}
