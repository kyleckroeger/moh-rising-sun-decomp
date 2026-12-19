// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "AvPlayer.h"

extern "C" {
int SNDSYS_inited();
void MEM_fill(void *, int, int);
void DEBUG_break();
int STREAM_create(int, int, int, void *, int);
int STREAM_queuefile(int, const char *, int, int);
int STREAM_queuemem(int, unsigned char *, int, int);
void STREAM_setpriority(int, int, int);
void STREAM_setfilter(int, int, int, int, int);
void *STREAM_taphandle(int, int);
int ASYNCFILE_load(const char *, int);
}

namespace RCMP {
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
} // namespace RCMP
