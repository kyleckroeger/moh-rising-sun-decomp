// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "AvPlayer.h"

extern "C" {
void STREAM_setpriority(int, int, int);
int ASYNCFILE_release(int, char **, int *);
int STREAM_queuemem(int, unsigned char *, int, int);
}

namespace RCMP {
inline void *AUDIO_PLAYER::operator new(unsigned int size) {
    return rcmp_sys.allocate("", size, 0, 0, (int)rcmp_sys.field8);
}

inline void *DECODER::operator new(unsigned int size) {
    return rcmp_sys.allocate("", size, 0, 0, (int)rcmp_sys.field8);
}

inline void *AV_MS_TIMER::operator new(unsigned int size) {
    return rcmp_sys.allocate("", size, 0, 0, (int)rcmp_sys.field8);
}

static inline int HasAllocator(const RCMP_SYSTEM *system) {
    return system->allocate && system->release;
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
} // namespace RCMP
