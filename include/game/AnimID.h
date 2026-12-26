// Sorted bank entries used by Animation.cpp. The two field names are inferred.
#ifndef GAME_ANIM_ID_H
#define GAME_ANIM_ID_H
struct AnimID {
    unsigned int hash;
    unsigned int index;
    void Set(const char *name, unsigned int index);
    static int Compare(const void *a, const void *b) {
        const AnimID *left = (const AnimID *)a;
        const AnimID *right = (const AnimID *)b;
        if (left->hash < right->hash) return -1;
        return left->hash > right->hash;
    }
};
#endif
