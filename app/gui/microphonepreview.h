#pragma once

#include <QObject>
#include "streaming/audio/MicAudioSender.h"

class MicrophonePreview : public QObject
{
    Q_OBJECT
public:
    Q_INVOKABLE bool start(const QString& device)
    {
        return m_Capture.start(device.toStdString(), MicAudioSender::Mode::Preview);
    }
    Q_INVOKABLE int level() const { return m_Capture.level(); }
    Q_INVOKABLE void stop() { m_Capture.stop(); }

private:
    MicAudioSender m_Capture;
};
