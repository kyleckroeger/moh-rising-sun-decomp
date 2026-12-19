// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic reference.
#ifndef GAME_ENEMY_TEAMS_H
#define GAME_ENEMY_TEAMS_H

// The caller's team determines which other teams count as enemies.
static inline bool AreEnemyTeams(unsigned char team, unsigned char other) {
    switch (team) {
    case 1:
        switch (other) {
        case 0:
        case 1:
            return false;
        case 2:
            return true;
        }
        break;
    case 2:
        switch (other) {
        case 0:
        case 2:
            return false;
        case 1:
            return true;
        }
        break;
    case 0:
        switch (other) {
        case 0:
            return false;
        case 1:
        case 2:
            return true;
        }
        break;
    }
    return false;
}

#endif
