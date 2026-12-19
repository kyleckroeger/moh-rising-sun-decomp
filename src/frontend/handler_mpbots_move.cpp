// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.

struct PlayerBox {
    signed char owner, unknown_1, unknown_2, unknown_3;
};
extern PlayerBox PlayerBoxes[4][3];

static int MoveMe(int player, int x, int y, int dir) {
    int result = -1;
    int col = 0;
    int row = 0;
    switch (dir) {
    case 1:
        col = x;
        row = (y + 2) % 3;
        break;
    case 2:
        col = x;
        row = (y + 1) % 3;
        break;
    case 3:
        col = (x + 3) % 4;
        row = y;
        break;
    case 4:
        col = (x + 1) % 4;
        row = y;
        break;
    }
    if (PlayerBoxes[col][row].owner == 0) {
        result = col + row * 4;
        PlayerBoxes[col][row].owner = player;
        if (row == 2) {
            for (int i = 3; i >= 0; --i)
                PlayerBoxes[i][row].owner = player;
        }
    } else if (PlayerBoxes[col][row].owner == player) {
        if (row == 2 && (dir == 1 || dir == 2)) {
            // This wraps until a free slot is found in the destination row.
            for (int j = 0; j < 4; j = (j + 1) % 4) {
                int next = dir == 1 ? 1 : 0;
                switch (j) {
                case 0:
                default: col = 1; break;
                case 1: col = 2; break;
                case 2: col = 0; break;
                case 3: col = 3; break;
                }
                if (!PlayerBoxes[col][next].owner) {
                    PlayerBoxes[col][next].owner = player;
                    result = col + next * 4;
                    break;
                }
            }
        } else
            return -1;
    } else
        result = MoveMe(player, col, row, dir);
    if (result != -1 && PlayerBoxes[x][y].owner == player) {
        PlayerBoxes[x][y].owner = 0;
        if (y == 2) {
            for (int i = 3; i >= 0; --i)
                PlayerBoxes[i][y].owner = 0;
        }
    }
    return result;
}
