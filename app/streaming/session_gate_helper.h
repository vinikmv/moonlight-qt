#pragma once

#include <Limelight.h>

inline bool shouldStartMicSender(bool toggleEnabled, uint32_t hostFlags)
{
    return toggleEnabled && (hostFlags & SS_FF_MIC_INPUT) != 0;
}

class MicOverlayVisibility
{
public:
    MicOverlayVisibility(uint32_t start, bool hasSender)
        : m_Start(start), m_NoticeMs(hasSender ? 0 : 8000) {}

    bool visible(uint32_t now, bool hasSender, bool muted, bool alwaysShow, bool stats)
    {
        if (hasSender && muted != m_Muted) {
            m_Muted = muted;
            m_Start = now;
            m_NoticeMs = 2000;
        }
        if (now - m_Start >= m_NoticeMs) m_NoticeMs = 0;
        return stats || (hasSender && alwaysShow) || m_NoticeMs != 0;
    }

private:
    uint32_t m_Start;
    uint32_t m_NoticeMs;
    bool m_Muted = false;
};
