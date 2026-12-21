// Sorted bank entries used by AnimationBank.cpp. The two field names are inferred.
#ifndef GAME_ANIM_ID_H
#define GAME_ANIM_ID_H
struct AnimID {
    unsigned int hash;
    unsigned int index;
    void Set(const char *name, unsigned int index);
    static int Compare(const void *, const void *);
};
#endif
