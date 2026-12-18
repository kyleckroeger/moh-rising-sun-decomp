// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include <string.h>
#include "SerializeInput.h"
#include "Toilet.h"

typedef _STL::map<_STL::string, EALA::Resource::Pointer<EALA::Character::State>, StringCompare> StateMap;
extern StateMap g_mapStates;

namespace EALA {
namespace Character {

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

} // namespace Character
} // namespace EALA
