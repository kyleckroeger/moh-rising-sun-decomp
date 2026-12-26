// RCMP::AV_PLAYER, the movie player (avplayer.cpp): the streams, the decoder and its callbacks, the audio and the timing.
// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "AvPlayer.h"
#include "EACore.h"
#include "SNDGlobals.h"
#include "SNDStream.h"

inline void *RCMP::CHUNK::operator new(unsigned int size) { return RCMP::rcmp_sys.Allocate("", size); }
inline void *RCMP::DECODER::operator new(unsigned int size) { return RCMP::rcmp_sys.Allocate("", size); }
inline void *RCMP::AUDIO_PLAYER::operator new(unsigned int size) { return RCMP::rcmp_sys.Allocate("", size); }
inline void *RCMP::AV_MS_TIMER::operator new(unsigned int size) { return RCMP::rcmp_sys.Allocate("", size); }

namespace RCMP {

// The streamer starts with no player and Init does the rest.
AV_PLAYER::AV_PLAYER(const char* video, int videoSize, const char* audio, int audioSize, LOAD_ENUM load, SOUND_ENUM sound) {
    Init(video, 0, videoSize, audio, 0, audioSize, load, sound);
}

static inline int HasAllocator(const RCMP_SYSTEM *system) {
    return system->allocate && system->release;
}

void AV_PLAYER::Init(const char *video, int videoBytes, int videoSize,
                     const char *audio, int audioBytes, int audioSize,
                     LOAD_ENUM load, SOUND_ENUM sound) {
    if (!SNDSYS_inited())
        sound = SOUND_OFF;
    MEM_fill(this, 0, sizeof(*this));
    m_load = load;
    m_noAudio = sound;
    m_videoData = 0;
    m_audioData = 0;
    m_videoFile = 0;
    m_audioFile = 0;
    m_frame = 0;
    m_timer = 0;
    m_decoder = 0;
    m_audio = 0;
    m_subtitles = 0;
    m_currentFrame = 0;
    m_video = video;
    m_audioName = audio;
    if (!HasAllocator(&rcmp_sys)) {
        DEBUG_break();
        return;
    }
    if (audio) {
        m_separateAudio = 1;
        m_videoBuffer = rcmp_sys.allocate("AV::VideoStreamBuffer", videoSize, 0, 0, (int)rcmp_sys.field8);
        m_audioBuffer = rcmp_sys.allocate("AV::AudioStreamBuffer", audioSize, 0, 0, (int)rcmp_sys.field8);
        m_stream = STREAM_create(2, 2, 1, m_videoBuffer, videoSize);
        m_audioStream = STREAM_create(2, 2, 1, m_audioBuffer, audioSize);
        STREAM_setpriority(m_audioStream, 152, 52);
        STREAM_setpriority(m_stream, 152, 52);
        STREAM_setfilter(m_stream, 1, 0xff, 'M', 1);
        STREAM_setfilter(m_stream, 2, 0, 0, -2);
        if (m_noAudio == SOUND_ON)
            STREAM_setfilter(m_audioStream, 1, 0xffff, 0x4353, 1);
        else
            STREAM_setfilter(m_audioStream, 1, 0xffff, 0x4353, -1);
        STREAM_setfilter(m_audioStream, 2, 0, 0, -2);
        if (m_load == LOAD_FILE) {
            m_audioFile = ASYNCFILE_load(audio, (int)rcmp_sys.field8);
            m_videoFile = ASYNCFILE_load(video, (int)rcmp_sys.field8);
        } else if (m_load == LOAD_STREAM) {
            m_audioQueue = STREAM_queuefile(m_audioStream, audio, 0, 0);
            m_videoQueue = STREAM_queuefile(m_stream, video, 0, 0);
        } else if (m_load == LOAD_MEMORY) {
            m_videoQueue = STREAM_queuemem(m_stream, (unsigned char *)m_video, videoBytes, 0);
            m_audioQueue = STREAM_queuemem(m_audioStream, (unsigned char *)m_audioName, audioBytes, 0);
        }
    } else {
        m_separateAudio = 0;
        m_videoBuffer = rcmp_sys.allocate("AV::VideoStreamBuffer", videoSize, 0, 0, (int)rcmp_sys.field8);
        m_audioBuffer = 0;
        m_stream = STREAM_create(2, 3, 2, m_videoBuffer, videoSize);
        m_audioStream = (int)STREAM_taphandle(m_stream, 2);
        STREAM_setpriority(m_audioStream, 152, 52);
        STREAM_setpriority(m_stream, 152, 52);
        STREAM_setfilter(m_stream, 1, 0xff, 'M', 1);
        STREAM_setfilter(m_stream, 3, 0, 0, -2);
        if (m_noAudio == SOUND_ON)
            STREAM_setfilter(m_stream, 2, 0xffff, 0x4353, 2);
        else
            STREAM_setfilter(m_stream, 2, 0xffff, 0x4353, -1);
        if (m_load == LOAD_FILE)
            m_videoFile = ASYNCFILE_load(video, (int)rcmp_sys.field8);
        else if (m_load == LOAD_STREAM)
            m_videoQueue = STREAM_queuefile(m_stream, video, 0, 0);
        else if (m_load == LOAD_MEMORY)
            m_videoQueue = STREAM_queuemem(m_stream, (unsigned char *)m_video, videoBytes, 0);
    }
}

// Loaded files go back through the file system's hook.
static inline void FileFree(void* p) {
    FILESYSOPTS opts;

    opts.size = 20;
    FILESYS_getopts(&opts);
    opts.mfree(p);
}

void AV_PLAYER::SetSubtitle(AV_SUBTITLE_ARRAY* subtitles) {
    m_subtitles = subtitles;
}

AV_PLAYER::~AV_PLAYER() {
    if (m_decoder) {
        delete m_decoder;
        m_decoder = 0;
    }
    if (m_audio) {
        delete m_audio;
        m_audio = 0;
    }
    if (m_timer) {
        delete m_timer;
        m_timer = 0;
    }
    STREAM_destroy(m_stream);
    m_stream = 0;
    if (m_separateAudio) {
        STREAM_destroy(m_audioStream);
        m_audioStream = 0;
    }
    if (m_videoData) {
        FileFree(m_videoData);
        m_videoData = 0;
    }
    if (m_audioData) {
        FileFree(m_audioData);
        m_audioData = 0;
    }
    if (m_videoBuffer) {
        rcmp_sys.release(m_videoBuffer);
        m_videoBuffer = 0;
    }
    if (m_audioBuffer) {
        rcmp_sys.release(m_audioBuffer);
        m_audioBuffer = 0;
    }
}


FRAME *AV_PLAYER::GetFirstFrame(unsigned int value, int startTime) {
    STREAM_setpriority(m_audioStream, 151, 51);
    STREAM_setpriority(m_stream, 151, 51);
    if (m_videoFile) {
        int size;
        ASYNCFILE_release(m_videoFile, &m_videoData, &size);
        m_videoQueue = STREAM_queuemem(m_stream, (unsigned char *)m_videoData, size, 0);
    }
    if (m_audioFile) {
        int size;
        ASYNCFILE_release(m_audioFile, &m_audioData, &size);
        m_audioQueue = STREAM_queuemem(m_audioStream, (unsigned char *)m_audioData, size, 0);
    }
    if (!m_separateAudio)
        m_audioQueue = m_videoQueue;
    if (!m_noAudio) {
        m_audio = new AUDIO_PLAYER(m_audioStream, m_audioQueue);
        m_audioSynced = m_audio->stream >= 0;
    } else {
        m_audioSynced = 0;
    }
    m_decoder = 0;
    if (HasAllocator(&rcmp_sys)) {
        m_streamer.player = this;
        CODEC_IDATA data(&m_streamer, StaticGetRCMPChunk, StaticReleaseRCMPChunk, value);
        m_decoder = new DECODER(&data);
    }
    m_currentFrame = m_decoder->GetFrame(0);
    m_timer = new AV_MS_TIMER;
    m_offset = m_timer->GetTime();
    m_audioPosition = 0;
    m_drift = 0;
    m_startTime = startTime;
    if (m_audio)
        m_audio->StartSound();
    SetSpeed(0x1000);
    return m_currentFrame;
}

FRAME *AV_PLAYER::GetFrame(float frame) {
    m_time = frame;
    m_currentFrame = m_decoder->GetFrame((unsigned int)frame);
    m_frame = m_decoder->GetCurrentFrameNumber();
    return m_currentFrame;
}

// A stand-in for a removed function: the pool holds the constant of one more unsigned conversion here.
unsigned int RemovedFunction(float value) {
    return (unsigned int)value;
}

bool AV_PLAYER::IsTimeForDecode() {
    unsigned int elapsed = SyncedAudioTime();
    float rate = m_decoder->GetFrameRate();

    m_time = (float)(elapsed + m_startTime) * 0.001f * rate;
    return m_time >= (float)m_frame + 1.0f;
}

int AV_PLAYER::SetSpeed(unsigned int speed) {
    if (speed > 0x4000)
        speed = 0x4000;
    if (m_audio)
        m_audio->SetSpeed(speed);
    return m_timer->SetSpeed(speed);
}

int AV_PLAYER::Pause() {
    return SetSpeed(0);
}

int AV_PLAYER::UnPause() {
    return SetSpeed(0x1000);
}

int AV_PLAYER::SetVol(unsigned int volume) {
    if (m_audio)
        return m_audio->SetVol(volume);
    return 0;
}

// Follows the audio stream's played position: the timer's offset moves by an eighth of the drift when that exceeds 264.
int AV_PLAYER::SyncedAudioTime() {
    unsigned int time = m_timer->GetTime();
    int elapsed = time - m_offset;

    if (m_audioSynced) {
        SNDSTREAMREQUESTSTATUS request;
        SNDSTREAMSTATUS status;

        SNDSYS_entercritical();
        SNDSTRM_status(m_audio->stream, &status);
        SNDSTRM_requeststatus(status.request, &request);
        SNDSYS_leavecritical();
        int position = request.played - SNDPROFILE_outputlatency();
        if (position > m_audioPosition) {
            int difference = position - elapsed;
            int drift = m_drift;
            m_audioPosition = position;
            m_drift = (drift - drift / 8) + difference;
            int magnitude = -m_drift;
            if (magnitude < m_drift)
                magnitude = m_drift;
            if (magnitude > 264) {
                m_offset -= m_drift / 8;
                m_drift = 0;
                elapsed = time - m_offset;
            }
        }
    }
    return elapsed;
}

int MAD_CODEC_is_chunk_for_codec(unsigned int);
CODEC *MAD_CODEC_create();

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

void AV_PLAYER::StaticGetRCMPChunk(DECODER* decoder, STREAMER* streamer, CHUNK** chunk) {
    streamer->player->GetRCMPChunk(decoder, chunk);
}

void AV_PLAYER::ReleaseRCMPChunk(CHUNK* chunk) {
    STREAM_release(m_stream, (unsigned char*)chunk->data);
    delete chunk;
}

void AV_PLAYER::StaticReleaseRCMPChunk(DECODER*, STREAMER* streamer, CHUNK* chunk) {
    streamer->player->ReleaseRCMPChunk(chunk);
}

}
