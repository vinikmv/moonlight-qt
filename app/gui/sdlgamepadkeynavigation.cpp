#include "sdlgamepadkeynavigation.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include "streaming/input/shortcut.h"
#include <QGuiApplication>
#include <QWindow>

#include <utility>

#include "settings/mappingmanager.h"

#define AXIS_NAVIGATION_REPEAT_DELAY 150

SdlGamepadKeyNavigation::SdlGamepadKeyNavigation(StreamingPreferences* prefs)
    : m_Prefs(prefs),
      m_Enabled(false),
      m_UiNavMode(false),
      m_FirstPoll(false),
      m_HasFocus(false),
      m_LastAxisNavigationEventTime(0)
{
    m_PollingTimer = new QTimer(this);
    connect(m_PollingTimer, &QTimer::timeout, this, &SdlGamepadKeyNavigation::onPollingTimerFired);
}

SdlGamepadKeyNavigation::~SdlGamepadKeyNavigation()
{
    disable();
}

void SdlGamepadKeyNavigation::enable()
{
    if (m_Enabled) {
        return;
    }

    // We have to initialize and uninitialize this in enable()/disable()
    // because we need to get out of the way of the Session class. If it
    // doesn't get to reinitialize the GC subsystem, it won't get initial
    // arrival events. Additionally, there's a race condition between
    // our QML objects being destroyed and SDL being deinitialized that
    // this solves too.
    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) failed: %s",
                     SDL_GetError());
        return;
    }

    MappingManager mappingManager;
    mappingManager.applyMappings();

    // Drop all pending gamepad add events. SDL will generate these for us
    // on first init of the GC subsystem. We can't depend on them due to
    // overlapping lifetimes of SdlGamepadKeyNavigation instances, so we
    // will attach ourselves.
    pumpGamepadEvents();
    SDL_FlushEvent(SDL_CONTROLLERDEVICEADDED);

    // Open all currently attached game controllers
    int numJoysticks = SDL_NumJoysticks();
    for (int i = 0; i < numJoysticks; i++) {
        if (SDL_IsGameController(i)) {
            SDL_GameController* gc = SDL_GameControllerOpen(i);
            if (gc != nullptr) {
                m_Gamepads.append(gc);
            }
        }
    }

    m_Enabled = true;

    // Start the polling timer if the window is focused
    updateTimerState();
}

void SdlGamepadKeyNavigation::disable()
{
    if (!m_Enabled) {
        return;
    }

    captureShortcut(false);
    m_Enabled = false;
    updateTimerState();
    Q_ASSERT(!m_PollingTimer->isActive());

    while (!m_Gamepads.isEmpty()) {
        SDL_GameControllerClose(m_Gamepads[0]);
        m_Gamepads.removeAt(0);
    }

    SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
}

void SdlGamepadKeyNavigation::notifyWindowFocus(bool hasFocus)
{
    if (!hasFocus) captureShortcut(false);
    m_HasFocus = hasFocus;
    updateTimerState();
}

void SdlGamepadKeyNavigation::captureShortcut(bool active)
{
    if (!active && !m_CaptureWindow) return;
    if (m_CaptureWindow) m_CaptureWindow->removeEventFilter(this);
    m_PendingModifier = 0;
    m_CaptureWindow = active && m_HasFocus ? QGuiApplication::focusWindow() : nullptr;
    if (m_CaptureWindow) m_CaptureWindow->installEventFilter(this);
    else emit shortcutCaptured({});
}

void SdlGamepadKeyNavigation::acceptShortcut(const QString& name)
{
    const Hotkey::Shortcut shortcut(name);
    if (!shortcut.valid() || shortcut.reserved()) {
        emit shortcutRejected(shortcut.reserved());
        return;
    }
    m_CaptureWindow->removeEventFilter(this);
    m_CaptureWindow = nullptr;
    emit shortcutCaptured(name);
}

bool SdlGamepadKeyNavigation::eventFilter(QObject* watched, QEvent* event)
{
    if (!m_CaptureWindow || watched != m_CaptureWindow || !m_CaptureWindow->isActive()) return false;
    if (event->type() == QEvent::MouseButtonPress) {
        const auto button = static_cast<QMouseEvent*>(event)->button();
        if (button != Qt::BackButton && button != Qt::ForwardButton) return false;
        acceptShortcut(button == Qt::BackButton ? "Mouse:4" : "Mouse:5");
        return true;
    }
    if (event->type() == QEvent::ShortcutOverride) {
        event->accept();
        return true;
    }
    if (event->type() != QEvent::KeyPress && event->type() != QEvent::KeyRelease) return false;
    const auto* e = static_cast<QKeyEvent*>(event);
    if (e->isAutoRepeat()) return true;
    const int key = e->key();
    if (event->type() == QEvent::KeyRelease) {
        if (key && m_PendingModifier == key)
            acceptShortcut(key == Qt::Key_Control ? "Ctrl" : key == Qt::Key_Alt ? "Alt" : "Shift");
        return true;
    }
    m_PendingModifier = 0;
    const auto mods = e->modifiers();
    if (key == Qt::Key_Escape) captureShortcut(false);
    else if (key == Qt::Key_AltGr || (mods & (Qt::GroupSwitchModifier | Qt::MetaModifier | Qt::KeypadModifier))) {
        emit shortcutRejected(false);
    }
    else if (key == Qt::Key_Control || key == Qt::Key_Alt || key == Qt::Key_Shift) {
        // A modifier alone is committed only on release, leaving time for a chord.
        const auto own = key == Qt::Key_Control ? Qt::ControlModifier :
                         key == Qt::Key_Alt ? Qt::AltModifier : Qt::ShiftModifier;
        if (!(mods & ~own)) m_PendingModifier = key;
    }
    else {
        QString name;
        if (mods & Qt::ControlModifier) name += "Ctrl+";
        if (mods & Qt::AltModifier) name += "Alt+";
        if (mods & Qt::ShiftModifier) name += "Shift+";
        if (key >= Qt::Key_F1 && key <= Qt::Key_F24) name += "F" + QString::number(key - Qt::Key_F1 + 1);
        else if ((key >= Qt::Key_A && key <= Qt::Key_Z) || (key >= Qt::Key_0 && key <= Qt::Key_9))
            name += QChar(ushort(key));
        else {
            switch (key) {
            case Qt::Key_Space: name += "Space"; break;
            case Qt::Key_Tab: case Qt::Key_Backtab: name += "Tab"; break;
            case Qt::Key_Return: name += "Return"; break;
            case Qt::Key_Backspace: name += "Backspace"; break;
            case Qt::Key_Left: name += "Left"; break;
            case Qt::Key_Right: name += "Right"; break;
            case Qt::Key_Up: name += "Up"; break;
            case Qt::Key_Down: name += "Down"; break;
            case Qt::Key_Home: name += "Home"; break;
            case Qt::Key_End: name += "End"; break;
            case Qt::Key_Insert: name += "Insert"; break;
            case Qt::Key_Delete: name += "Delete"; break;
            case Qt::Key_PageUp: name += "PageUp"; break;
            case Qt::Key_PageDown: name += "PageDown"; break;
            default: emit shortcutRejected(false); return true;
            }
        }
        acceptShortcut(name);
    }
    return true;
}

void SdlGamepadKeyNavigation::onPollingTimerFired()
{
    SDL_Event event;

    // Pump all gamepad events before processing
    pumpGamepadEvents();

    // Discard any pending button events on the first poll to avoid picking up
    // stale input data from the stream session (like the quit combo).
    if (m_FirstPoll) {
        SDL_FlushEvent(SDL_CONTROLLERBUTTONDOWN);
        SDL_FlushEvent(SDL_CONTROLLERBUTTONUP);
        m_FirstPoll = false;
    }

    // Peep events rather than polling to avoid calling SDL_PumpEvents()
    while (SDL_PeepEvents(&event, 1, SDL_GETEVENT, SDL_FIRSTEVENT, SDL_LASTEVENT) == 1) {
        switch (event.type) {
        case SDL_QUIT:
            // SDL may send us a quit event since we initialize
            // the video subsystem on startup. If we get one,
            // forward it on for Qt to take care of.
            QCoreApplication::instance()->quit();
            break;
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP:
        {
            if (event.cbutton.which == m_CapturedPad && event.cbutton.button == m_CapturedButton) {
                if (event.type == SDL_CONTROLLERBUTTONUP) m_CapturedPad = -1;
                break;
            }
            if (m_CaptureWindow) {
                if (event.type == SDL_CONTROLLERBUTTONDOWN && m_CaptureWindow->isActive()) {
                    const char* name = SDL_GameControllerGetStringForButton(SDL_GameControllerButton(event.cbutton.button));
                    m_CapturedPad = event.cbutton.which;
                    m_CapturedButton = event.cbutton.button;
                    acceptShortcut("Pad:" + QString::fromLatin1(name));
                }
                break;
            }
            QEvent::Type type =
                    event.type == SDL_CONTROLLERBUTTONDOWN ?
                        QEvent::Type::KeyPress : QEvent::Type::KeyRelease;

            // Swap face buttons if needed
            if (m_Prefs->swapFaceButtons) {
                switch (event.cbutton.button) {
                case SDL_CONTROLLER_BUTTON_A:
                    event.cbutton.button = SDL_CONTROLLER_BUTTON_B;
                    break;
                case SDL_CONTROLLER_BUTTON_B:
                    event.cbutton.button = SDL_CONTROLLER_BUTTON_A;
                    break;
                case SDL_CONTROLLER_BUTTON_X:
                    event.cbutton.button = SDL_CONTROLLER_BUTTON_Y;
                    break;
                case SDL_CONTROLLER_BUTTON_Y:
                    event.cbutton.button = SDL_CONTROLLER_BUTTON_X;
                    break;
                }
            }

            switch (event.cbutton.button) {
            case SDL_CONTROLLER_BUTTON_DPAD_UP:
                if (m_UiNavMode) {
                    // Back-tab
                    sendKey(type, Qt::Key_Tab, Qt::ShiftModifier);
                }
                else {
                    sendKey(type, Qt::Key_Up);
                }
                break;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                if (m_UiNavMode) {
                    sendKey(type, Qt::Key_Tab);
                }
                else {
                    sendKey(type, Qt::Key_Down);
                }
                break;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                sendKey(type, Qt::Key_Left);
                break;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                sendKey(type, Qt::Key_Right);
                break;
            case SDL_CONTROLLER_BUTTON_A:
                if (m_UiNavMode) {
                    sendKey(type, Qt::Key_Space);
                }
                else {
                    sendKey(type, Qt::Key_Return);
                }
                break;
            case SDL_CONTROLLER_BUTTON_B:
                sendKey(type, Qt::Key_Escape);
                break;
            case SDL_CONTROLLER_BUTTON_X:
                sendKey(type, Qt::Key_Menu);
                break;
            case SDL_CONTROLLER_BUTTON_Y:
            case SDL_CONTROLLER_BUTTON_START:
                // HACK: We use this keycode to inform main.qml
                // to show the settings when Key_Menu is handled
                // by the control in focus.
                sendKey(type, Qt::Key_Hangup);
                break;
            default:
                break;
            }
            break;
        }
        case SDL_CONTROLLERDEVICEADDED:
            SDL_GameController* gc = SDL_GameControllerOpen(event.cdevice.which);
            if (gc != nullptr) {
                // SDL_CONTROLLERDEVICEADDED can be reported multiple times for the same
                // gamepad in rare cases, because SDL doesn't fixup the device index in
                // the SDL_CONTROLLERDEVICEADDED event if an unopened gamepad disappears
                // before we've processed the add event.
                if (!m_Gamepads.contains(gc)) {
                    m_Gamepads.append(gc);
                }
                else {
                    // We already have this game controller open
                    SDL_GameControllerClose(gc);
                }
            }
            break;
        }
    }

    if (m_CaptureWindow) return;

    // Handle analog sticks by polling
    for (auto gc : std::as_const(m_Gamepads)) {
        short leftX = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX);
        short leftY = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY);
        if (SDL_GetTicks() - m_LastAxisNavigationEventTime < AXIS_NAVIGATION_REPEAT_DELAY) {
            // Do nothing
        }
        else if (leftY < -30000) {
            if (m_UiNavMode) {
                // Back-tab
                sendKey(QEvent::Type::KeyPress, Qt::Key_Tab, Qt::ShiftModifier);
                sendKey(QEvent::Type::KeyRelease, Qt::Key_Tab, Qt::ShiftModifier);
            }
            else {
                sendKey(QEvent::Type::KeyPress, Qt::Key_Up);
                sendKey(QEvent::Type::KeyRelease, Qt::Key_Up);
            }

            m_LastAxisNavigationEventTime = SDL_GetTicks();
        }
        else if (leftY > 30000) {
            if (m_UiNavMode) {
                sendKey(QEvent::Type::KeyPress, Qt::Key_Tab);
                sendKey(QEvent::Type::KeyRelease, Qt::Key_Tab);
            }
            else {
                sendKey(QEvent::Type::KeyPress, Qt::Key_Down);
                sendKey(QEvent::Type::KeyRelease, Qt::Key_Down);
            }

            m_LastAxisNavigationEventTime = SDL_GetTicks();
        }
        else if (leftX < -30000) {
            sendKey(QEvent::Type::KeyPress, Qt::Key_Left);
            sendKey(QEvent::Type::KeyRelease, Qt::Key_Left);
            m_LastAxisNavigationEventTime = SDL_GetTicks();
        }
        else if (leftX > 30000) {
            sendKey(QEvent::Type::KeyPress, Qt::Key_Right);
            sendKey(QEvent::Type::KeyRelease, Qt::Key_Right);
            m_LastAxisNavigationEventTime = SDL_GetTicks();
        }
    }
}

void SdlGamepadKeyNavigation::sendKey(QEvent::Type type, Qt::Key key, Qt::KeyboardModifiers modifiers)
{
    QGuiApplication* app = static_cast<QGuiApplication*>(QGuiApplication::instance());
    QWindow* focusWindow = app->focusWindow();
    if (focusWindow != nullptr) {
        QKeyEvent keyPressEvent(type, key, modifiers);
        app->sendEvent(focusWindow, &keyPressEvent);
    }
}

void SdlGamepadKeyNavigation::updateTimerState()
{
    if (m_PollingTimer->isActive() && (!m_HasFocus || !m_Enabled)) {
        m_PollingTimer->stop();
    }
    else if (!m_PollingTimer->isActive() && m_HasFocus && m_Enabled) {
        // Flush events on the first poll
        m_FirstPoll = true;

        // Poll every 50 ms for a new joystick event
        m_PollingTimer->start(50);
    }
}

void SdlGamepadKeyNavigation::pumpGamepadEvents()
{
#if !defined(STEAM_LINK) && !defined(Q_OS_WIN32)
    // We avoid using SDL_PumpEvents() when the video subsystem is initialized,
    // because the SystemPropertyQueryThread might post a queued callback to
    // shut down the video subsystem. If that runs inside SDL_PumpEvents(),
    // it can cause a crash. This can happen with libdecor-gtk, which pumps
    // the same Glib main loop that Qt uses for queued connections.
    //
    // NB: We exempt Steam Link and Windows because both platforms keep the
    // video subsystem initialized all the time, so the race cannot happen.
    if (SDL_WasInit(SDL_INIT_VIDEO)) {
        SDL_JoystickUpdate();
    }
    else
#endif
    {
        SDL_PumpEvents();
    }
}

void SdlGamepadKeyNavigation::setUiNavMode(bool uiNavMode)
{
    m_UiNavMode = uiNavMode;
}

int SdlGamepadKeyNavigation::getConnectedGamepads()
{
    Q_ASSERT(m_Enabled);

    int count = 0;
    int numJoysticks = SDL_NumJoysticks();
    for (int i = 0; i < numJoysticks; i++) {
        if (SDL_IsGameController(i)) {
            count++;
        }
    }

    return count;
}
