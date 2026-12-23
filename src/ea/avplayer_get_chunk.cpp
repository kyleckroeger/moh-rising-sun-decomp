// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "AvPlayer.h"

extern "C" {
unsigned char *STREAM_get(int);
int STREAM_isendofstream(int);
void STREAM_release(int, unsigned char *);
int SYNCTASK_run(int);
}

namespace RCMP {
int MAD_CODEC_is_chunk_for_codec(unsigned int);
CODEC *MAD_CODEC_create();

static inline void *Allocate(RCMP_SYSTEM &sys, const char *name, unsigned int size) {
    return sys.allocate(name, size, 0, 0, (int)sys.field8);
}

inline void *CHUNK::operator new(unsigned int size) {
    return Allocate(rcmp_sys, "", size);
}

static inline unsigned int LittleWord(const unsigned char *p) {
    return ((unsigned int)p[3] << 24) | (p[2] << 16) | (p[1] << 8) | p[0];
}

static inline int HasCodec(DECODER *decoder) {
    return decoder->codec ? 1 : 0;
}

void AV_PLAYER::GetRCMPChunk(DECODER *decoder, CHUNK **out) {
    int stream = m_stream;
    int kind = 0;
    *out = 0;
    do {
        unsigned char *data = STREAM_get(stream);
        SYNCTASK_run(0);
        if (data) {
            unsigned int tag = ((unsigned int)data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
            if (MAD_CODEC_is_chunk_for_codec(tag))
                kind = 2;
            if (kind) {
                CHUNK *chunk = new CHUNK;
                *out = chunk;
                chunk->data = data;
                if (kind == 2) {
                    chunk->size = LittleWord(data + 4);
                    chunk->next = data;
                } else {
                    chunk->size = LittleWord(data + 4);
                    chunk->next = data + 8;
                }
                if (!HasCodec(decoder) && kind == 2) {
                    if (decoder->ChooseCodec(MAD_CODEC_create(), chunk) != 2)
                        decoder->FreeChosenCodec();
                }
                break;
            }
            // The rejected tag is also written as a terminated four-byte string.
            union {
                unsigned int word;
                char bytes[5];
            } text;
            text.word = tag;
            text.bytes[4] = 0;
            STREAM_release(stream, data);
        }
    } while (!STREAM_isendofstream(stream));
}
} // namespace RCMP
