// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneNode.h"

static int BumpType(EClsnId lhs, EClsnId rhs) {
    int groups[][2] = {
        {2, 0}, {13, 0}, {1, 1}, {5, 1}, {7, 2}, {25, 2}, {-1, 2}
    };
    int left = -1;
    int right = -1;
    for (unsigned i = 0; i < sizeof(groups) / sizeof(groups[0]); ++i) {
        if (lhs == groups[i][0]) left = groups[i][1];
        if (rhs == groups[i][0]) right = groups[i][1];
    }
    int events[][3] = {
        {0, 0, 190}, {0, 1, 189}, {0, 2, 191},
        {1, 0, 189}, {1, 1, 190}, {1, 2, 191},
        {2, 0, 191}, {2, 1, 191}, {2, 2, 191}
    };
    int result = -1;
    for (unsigned i = 0; i < sizeof(events) / sizeof(events[0]); ++i) {
        if (left == events[i][0] && right == events[i][1]) {
            result = events[i][2];
            break;
        }
    }
    return result;
}
