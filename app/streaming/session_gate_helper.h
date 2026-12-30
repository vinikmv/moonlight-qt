#pragma once

#include <Limelight.h>

inline bool shouldStartMicSender(bool toggleEnabled, uint32_t hostFlags)
{
    return toggleEnabled && (hostFlags & SS_FF_MIC_INPUT) != 0;
}
