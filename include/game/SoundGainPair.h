#ifndef GAME_SND_GAIN_PAIR_H
#define GAME_SND_GAIN_PAIR_H
// Target-derived layout. See docs/Sound.md.
struct SNDGAINPAIR {
    float sine;
    float cosine;
};

void SNDI_equalpower(SNDGAINPAIR *, int end, int start, int position);
#endif
