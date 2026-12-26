// Scoped operation models, not complete historical class declarations.
// Member/helper names and source factoring are reconstruction choices; see docs/GameAlgorithms.md.
#ifndef MOH_GAME_ALGORITHM_TYPES_H
#define MOH_GAME_ALGORITHM_TYPES_H
#include "../game/ScoreInfo.h"
#include "../game/CMatrix.h"
#include "../game/DrawCommand.h"
struct DrawCommandData {
    CMatrix transform;
    DrawCommand command;
    DrawCommandData() {}
#ifdef GAME_WHOLE_FILE
    DrawCommandData(const DrawCommandData &other) : transform(other.transform), command(other.command) {}
#else
    DrawCommandData(const DrawCommandData &other) {
        transform = other.transform;
        command = other.command;
    }
#endif
    bool operator<(const DrawCommandData &other) const { return command < other.command; }
};
typedef char ScoreInfoStorageCheck[sizeof(ScoreInfo) == 20 ? 1 : -1];
typedef char DrawCommandDataStorageCheck[sizeof(DrawCommandData) == 96 ? 1 : -1];
#endif
