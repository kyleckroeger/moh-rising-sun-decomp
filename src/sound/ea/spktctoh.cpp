// SNDPKTPLAYI_voicetopackethandle: the packet player that owns a voice, or -1.
// Adapted from the Frontline decompilation (CC0); see docs/research/frontline-audio.md.
#include "SNDPacketPlayer.h"
#include "SNDGlobals.h"

int SNDVOICEI_get(int);

int SNDPKTPLAYI_voicetopackethandle(int voice) {
    int i;

    for (i = 0; i < sndgs.opts.packetPlayers; i++) {
        SNDPKTPLAYER* player = sndpps.players[i];

        if (player && SNDVOICEI_get(player->handle) == voice)
            return i;
    }
    return -1;
}
