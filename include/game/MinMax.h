#ifndef GAME_MINMAX_H
#define GAME_MINMAX_H

// The game's own max and min take and return values, as their symbols show. An unordered pair gives b.
template <class T> T max(T a, T b) {
    if (a >= b)
        return a;
    return b;
}

template <class T> T min(T a, T b) {
    if (a <= b)
        return a;
    return b;
}

#endif
