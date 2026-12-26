// The base of RCMP, the movie player (rcmpbase.cpp): its memory hooks, and the decoder, which gets chunks from a stream and
// hands them to a codec. AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "Rcmp.h"

namespace RCMP {
RCMP_SYSTEM rcmp_sys;

RCMP_SYSTEM::RCMP_SYSTEM() {
    allocate = 0;
    release = 0;
}

DECODER::DECODER(const CODEC_IDATA *data) {
    idata = *data;
    codec = 0;
    pending = 0;
}

DECODER::~DECODER() {
    FreeChosenCodec();
}

int DECODER::ChooseCodec(CODEC *chosen, CHUNK *chunk) {
    pending = chunk;
    codec = chosen;
    return codec->Init(this, chunk);
}

void DECODER::FreeChosenCodec() {
    if (codec) {
        delete codec;
        codec = 0;
    }
}

unsigned int DECODER::GetCurrentFrameNumber() {
    if (!codec)
        return 0;
    return codec->GetCurrentFrameNumber();
}

float DECODER::GetFrameRate() {
    if (!codec)
        return 0.0f;
    return codec->GetFrameRate();
}

FRAME *DECODER::GetFrame(unsigned int frame) {
    if (!codec && !pending)
        idata.getChunk(this, idata.streamer, &pending);
    if (!codec)
        return 0;
    return codec->GetFrame(frame);
}

void DECODER::ReleaseFrame(FRAME *frame) {
    codec->ReleaseFrame(frame);
}

CHUNK *DECODER::GetChunk() {
    CHUNK *chunk;
    CHUNK *result = pending;
    if (!result) {
        idata.getChunk(this, idata.streamer, &chunk);
        result = chunk;
    } else {
        chunk = result;
        pending = 0;
    }
    return result;
}

void DECODER::ReleaseChunk(CHUNK *chunk) {
    idata.releaseChunk(this, idata.streamer, chunk);
}

CHUNK::CHUNK() {
    next = 0;
    size = 0;
    data = 0;
}

CODEC_IDATA::CODEC_IDATA() : streamer(0), getChunk(0), releaseChunk(0), value(2) {
}

CODEC_IDATA::CODEC_IDATA(STREAMER *s, GETCHUNKFUNC get, RELEASECHUNKFUNC release, unsigned int v) {
    value = v;
    streamer = s;
    getChunk = get;
    releaseChunk = release;
}
}
