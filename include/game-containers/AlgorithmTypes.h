// Scoped operation models, not complete historical class declarations.
// Member/helper names and source factoring are reconstruction choices; see docs/GameAlgorithms.md.
#ifndef MOH_GAME_ALGORITHM_TYPES_H
#define MOH_GAME_ALGORITHM_TYPES_H
#include "ContainerTypes.h"
struct ScoreInfo {
    unsigned char unresolved_00[12] __attribute__((aligned(4)));
    int field_0c;
    unsigned char unresolved_10[4];
    bool operator<(const ScoreInfo &other) const { return field_0c > other.field_0c; }
};
class SortByTeamAndScore {
    int field_00;

  public:
    bool operator()(const HandlerLeaderboard::Player &a,
                    const HandlerLeaderboard::Player &b) const {
        if (field_00 >= 0 && a.field_18 != b.field_18)
            return a.field_18 == field_00;
        if (a.field_10 != b.field_10)
            return a.field_10 > b.field_10;
        if (a.field_0c != b.field_0c)
            return a.field_0c < b.field_0c;
        if (a.field_1c != b.field_1c)
            return a.field_1c < b.field_1c;
        return a.field_14 < b.field_14;
    }
};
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
