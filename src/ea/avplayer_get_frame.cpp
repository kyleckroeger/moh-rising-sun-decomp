// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "AvPlayer.h"

namespace RCMP {
FRAME *AV_PLAYER::GetFrame(float frame) {
    m_time = frame;
    m_currentFrame = m_decoder->GetFrame((unsigned int)frame);
    m_frame = m_decoder->GetCurrentFrameNumber();
    return m_currentFrame;
}
} // namespace RCMP
