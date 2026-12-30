#pragma once

#include <QTimer>
#include <QEvent>
#include <QPointer>
#include <QWindow>

#include "SDL_compat.h"

#include "settings/streamingpreferences.h"

class SdlGamepadKeyNavigation : public QObject
{
    Q_OBJECT

public:
    SdlGamepadKeyNavigation(StreamingPreferences* prefs);

    ~SdlGamepadKeyNavigation();

    Q_INVOKABLE void enable();

    Q_INVOKABLE void disable();

    Q_INVOKABLE void notifyWindowFocus(bool hasFocus);

    Q_INVOKABLE void setUiNavMode(bool settingsMode);

    Q_INVOKABLE int getConnectedGamepads();

    Q_INVOKABLE void captureShortcut(bool active);

signals:
    void shortcutCaptured(QString name);
    void shortcutRejected(bool reserved);

private:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void acceptShortcut(const QString& name);
    QPointer<QWindow> m_CaptureWindow;
    int m_PendingModifier = 0;
    SDL_JoystickID m_CapturedPad = -1;
    int m_CapturedButton = -1;

    void sendKey(QEvent::Type type, Qt::Key key, Qt::KeyboardModifiers modifiers = Qt::NoModifier);

    void updateTimerState();

    void pumpGamepadEvents();

private slots:
    void onPollingTimerFired();

private:
    StreamingPreferences* m_Prefs;
    QTimer* m_PollingTimer;
    QList<SDL_GameController*> m_Gamepads;
    bool m_Enabled;
    bool m_UiNavMode;
    bool m_FirstPoll;
    bool m_HasFocus;
    Uint32 m_LastAxisNavigationEventTime;
};
