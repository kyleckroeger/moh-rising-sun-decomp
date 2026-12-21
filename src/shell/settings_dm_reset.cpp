// AI-assisted GR8E69 reconstruction. See docs/research/frontend-profile-reset.md.
#include "GameSettingsViews.h"

static inline void ResetStats(SDMStats *stats) {
    stats->unknown_0 = 0;
    stats->kills = 0;
    stats->deaths = 0;
    stats->score = 0;
    stats->teamKills = 0;
    stats->unknown_14 = 0;
}

void SCoreGameSettings::ResetDMStats() {
    for (int i = 0; i < 8; ++i)
        ResetStats(&dmStats[i]);
    teamScore[0] = teamScore[1] = 0;
}
