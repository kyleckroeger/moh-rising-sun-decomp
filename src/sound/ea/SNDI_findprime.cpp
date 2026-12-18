// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
// Both search loops retain a zero flag test at the back edge.
int SNDI_cheapsqrt(int value) {
    int i = 0;
    int done = 0;
    while (!done) {
        int square = i * i;
        ++i;
        if (square == value)
            return i - 1;
        if (square > value)
            return i - 2;
    }
    return 0;
}

int SNDI_findprime(int rate, int delay) {
    int value = delay * rate / 1000;
    if (value < 3)
        value = 3;
    int done = 0;
    while (!done) {
        int limit = SNDI_cheapsqrt(value) + 1;
        for (int i = 2; i <= limit; ++i) {
            if (value % i == 0) {
                ++value;
                break;
            }
            if (i == limit)
                return value;
        }
    }
    return 0;
}
