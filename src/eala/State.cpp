// AI-assisted reconstruction of source/Character/State.cpp; see docs/Animation.md.
#include "profile.h"
#include "CharacterOperation.h"
#include "CRC.h"
#include <stdio.h>
#include <string.h>
#include "CharacterAnimation.h"
#include "SerializeInput.h"
#include "Toilet.h"

typedef _STL::map<_STL::string, EALA::Resource::Pointer<EALA::Character::State>, StringCompare> StateMap;
StateMap g_mapStates;

namespace EALA {
namespace Character {

State::State() : names(0) {}

// Builds the name table and, when the state carries an animation bank in its file image, loads it.
void State::Init() {
    names = new ("source/Character/State.cpp:71") NameMap;
    if (fileData) {
        loader = EAGLLoader::LoadFromMemory(fileData, fileSize, 0);
        EAGL::DynamicLoader::Symbol symbol;
        int iterator = 0;
        EAGL::DynamicLoader *dynamicLoader = loader->dynamicLoader;
        dynamicLoader->GetNextSymbol(EAGL::DynamicLoader::AnimBankType, iterator, symbol);
        dynamicLoader->Release();
        bank = (EAGLAnim::AnimBank *)symbol.data;
    }
    for (unsigned int i = 0; i < substateCount; i++) {
        if (substates[i]->name.text)
            (*names)[_STL::string(substates[i]->name.text)] = i;
    }
}

void *State::operator new(unsigned int, void *where) { return where; }

void State::operator delete(void *) {}

State::~State() {
    delete names;
    names = 0;
}

unsigned int State::SizeOf(unsigned int substates) { return substates * 4 + 40; }

void State::UnloadAll() { g_mapStates.clear(); }

// Stand-in. Proven: the original's constant pool has this allocation label between Init's and Load's strings, and no
// surviving function uses it. It names this file, so no header or shared macro supplied it, and none of the code
// around it still allocates anything. Guessed: its place between UnloadAll and Load, its name, and that it allocated a
// state, for which SizeOf and the placement new exist.
State *State::UnknownBeforeLoad(unsigned int substates) {
    return new (DWI_alloc("source/Character/State.cpp:182", SizeOf(substates), 1024)) State;
}

static inline State *ReadState(Serialize::In &stream) {
    State *state;
    {
        Serialize::In::Ranges ranges;
        stream.ranges = &ranges;
        state = (State *)stream.base;
        stream.start(state, State::SizeOf(state->substateCount), 4);
        stream << *state;
        stream.finish(state);
        stream.ranges = 0;
    }
    return state;
}

Resource::Pointer<State> State::Load(const char *name) {
    // The original assumes a bounded name of at least four characters.
    int length = strlen(name);
    char file[256];
    strncpy(file, name, 255);
    if (file[length - 4] == '.') {
        file[length - 4] = 0;
        length -= 4;
    }
    int i = length;
    while (i && file[i - 1] != '\\' && file[i - 1] != '/')
        --i;
    char leaf[256];
    const char *key = file;
    if (i) {
        strncpy(leaf, file + i, 255);
        key = leaf;
    }

    {
        StateMap::iterator found = g_mapStates.find(key);
        if (found != g_mapStates.end())
            return found->second;
    }

    char path[260];
    strcpy(path, key);
    strcat(path, ".aso");
    int size;
    char *data = (char *)TLT_LoadFileFromLevelBigFile(path, &size);
    if (data) {
        Serialize::In stream(data, size);
        State *state = ReadState(stream);
        state->Init();
        g_mapStates[key] = state;
        return state;
    }
    return 0;
}

Resource::Pointer<Animation> State::Cache(unsigned int index) {
    Pointer<Animation> animation = Animation::Alloc(index, bank);
    return animation;
}

Resource::Pointer<Task> State::EvalSubstate(unsigned int substate, Task *parent) {
    Operation *operation = substates[substate]->operation;
    Pointer<State> self(this);
    Pointer<Task> task = operation->Eval(self, substate, parent);
    for (unsigned int jumps = 0; task.IsValid() && task->AsJump() && jumps < 10; jumps++) {
        operation = substates[task->AsJump()->target]->operation;
        task = operation->Eval(self, task->AsJump()->target, parent);
    }
    return task;
}

// Stand-in. Proven: the original's constant pool has the string ")" here, between Load's and GetSubstateIndex's, and
// no surviving function uses it. Guessed: everything else, including that a function of its own held it.
const char *State::UnknownBeforeGetSubstateIndex() { return ")"; }

unsigned int State::GetSubstateIndex(const char *name) {
    if (!name || !*name)
        return 0;
    _STL::string key(name);
    NameMap::iterator found = names->find(key);
    if (found == names->end()) {
        for (found = names->begin(); found != names->end(); ++found)
            printf("substate: %s\n", (*found).first.c_str());
        DebugMsg("Could not find substate: %s.\n", name);
        return 0;
    }
    return (*found).second;
}

Resource::Pointer<Task> State::FindAuthoredTransition(Task *task, unsigned int fromPose, unsigned int toPose) {
    for (unsigned int i = 0; i < substateCount; i++) {
        Operation *operation = substates[i]->operation;
        if (operation->IsAuthoredTransition(fromPose, toPose)) {
            Pointer<State> self(this);
            return operation->Eval(self, toPose, task);
        }
    }
    return 0;
}

} // namespace Character
} // namespace EALA

Serialize::Any &operator<<(Serialize::Any &stream, EALA::Character::Substate &substate) {
    stream << (Serializable *&)substate.operation << substate.name << substate.unknown_00;
    return stream;
}

static inline void SerializeSubstate(Serialize::Any &stream, EALA::Character::Substate *&substate) {
    if (stream.serialize_ptr(&substate, substate)) {
        stream.start(substate, sizeof(EALA::Character::Substate), 4);
        stream << *substate;
        stream.finish(substate);
    }
}

Serialize::Any &operator<<(Serialize::Any &stream, EALA::Character::State &state) {
    if (stream.in())
        new (&state) EALA::Character::State();
    stream << state.version[0] << state.version[1] << state.version[2] << state.version[3];
    stream << state.fileSize;
    if (state.fileSize)
        WriteScript(stream, SerializedScriptBlock(&state.fileData, state.fileData, state.fileSize, 16));
    stream << state.unknown_20 << state.substateCount;
    for (unsigned int i = 0; i < state.substateCount; i++) {
        SerializeSubstate(stream, state.substates[i]);
    }
    return stream;
}
