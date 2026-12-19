#ifndef GAME_SOUND_TIMBRE_H
#define GAME_SOUND_TIMBRE_H

// Adapted from Frontline include/game/SNDBank.h (CC0) with Codex.
// See docs/research/frontline-audio.md. The six-channel arrays and tag
// ranges come from GR8E69's parser. Member names are inferred.
// This is the bank-side view required by the two mangled timbre symbols.
// SoundPacket.h has a separate minimal view for its own translation units.
struct SNDIPATCHHEADER {
    short detuneRange;
    unsigned char codecVersion;
    signed char channels;
    short detune;
    short detuneRandom;
    signed char lowVelocity;
    signed char highVelocity;
    signed char lowKey;
    signed char highKey;
    signed char priority;
    signed char rootKey;
    unsigned char unknown0e;
    unsigned char envStages;
    signed char wheelRange;
    signed char pan;
    signed char panRandom;
    unsigned char type;
    signed char volume;
    signed char volumeRandom;
    unsigned char fxSend;
    signed char userdatacount;
    unsigned short rendermode;
    signed char envelopeLevel;
    unsigned char volLfoLength;
    signed char volLfoRandom;
    unsigned char pitchLfoLength;
    unsigned char pitchLfoRandom;
    unsigned char unknown1f;
    signed char* volumeCurve;
    signed char* wheelCurve;
    int* envelope;
    signed char* volLfo;
    signed char* pitchLfo;
    unsigned char* userdata[4];
    int userdatasize[4];
    short pitchLfoDepth;
    unsigned short rate;
    unsigned int length;
    unsigned int loopStart;
    int loopEnd;
    unsigned char** data;
    int offsets[6];                 // Tags 136, 137, 148, 149, 162, 163.
    int loopDataOffset[6];          // Tags 26, 38 through 42.
    int stretch[6];                 // Tags 152 through 155, 164, 165.
    short stretchSize[6];
    unsigned short azimuths[6];
    unsigned char* coefs[6];
    unsigned short* loopContext[6];
    unsigned char* start;
    unsigned char unknownFC[4];     // Complete the caller's 256-byte slot.
};
typedef char SoundTimbreSizeCheck[sizeof(SNDIPATCHHEADER) == 256 ? 1 : -1];

#endif
