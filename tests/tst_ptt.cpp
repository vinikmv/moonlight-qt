#include <QtTest>
#include "streaming/session.h"
#include "streaming/streamutils.h"
#include "settings/mappingmanager.h"

// Only the network and the unrelated desktop/session actions are stand-ins.
static QList<int> keys, mouse, pads;
static std::atomic<int> frames{0};
int LiSendMicAudioFrame(const unsigned char*, int, uint16_t) { ++frames; return 0; }
int LiSendKeyboardEvent2(short key, char action, char, char) {
    keys << (action == KEY_ACTION_DOWN ? 1 : -1) * (key & 255);
    return 0;
}
int LiSendMouseButtonEvent(char action, int button) {
    mouse << (action == BUTTON_ACTION_PRESS ? button : -button);
    return 0;
}
int LiSendMultiControllerEvent(uint8_t, uint16_t, int buttons, unsigned char, unsigned char,
                               short, short, short, short) { pads << buttons; return 0; }
int LiSendControllerArrivalEvent(uint8_t, uint16_t, uint8_t, uint32_t, uint16_t) { return 0; }
int LiSendControllerBatteryEvent(uint8_t, uint8_t, uint8_t) { return 0; }
int LiSendMouseMoveEvent(short, short) { return 0; }
int LiSendMousePositionEvent(short, short, short, short) { return 0; }
int LiSendControllerTouchEvent2(uint8_t, uint8_t, uint8_t, uint32_t, float, float, float) { return 0; }
int LiSendControllerMotionEvent(uint8_t, uint8_t, float, float, float) { return 0; }
int LiSendHighResScrollEvent(short) { return 0; }
int LiSendHighResHScrollEvent(short) { return 0; }
void SdlInputHandler::handleAbsoluteFingerEvent(SDL_TouchFingerEvent*) {}
void SdlInputHandler::handleRelativeFingerEvent(SDL_TouchFingerEvent*) {}
int LiSendScrollEvent(signed char) { return 0; }
int LiSendHScrollEvent(signed char) { return 0; }
int LiSendUtf8TextEvent(const char*, unsigned int) { return 0; }
Session* Session::s_ActiveSession = nullptr;
void Session::toggleFullscreen() {}
void Session::notifyMouseEmulationMode(bool) {}
void Session::setShouldExit(bool) {}
bool Overlay::OverlayManager::isOverlayEnabled(Overlay::OverlayType) { return false; }
void Overlay::OverlayManager::setOverlayState(Overlay::OverlayType, bool) {}
MappingManager::MappingManager() = default;
void MappingManager::applyMappings() {}
void StreamUtils::scaleSourceToDestinationSurface(SDL_Rect*, SDL_Rect*) {}

class PttTests : public QObject
{
    Q_OBJECT
    QTemporaryDir dir;
    SDL_Window* window;
    StreamingPreferences* prefs;
    MicAudioSender mic;
    std::unique_ptr<SdlInputHandler> input;

    void bind(QString shortcut, bool pass = false, bool available = true) {
        input.reset();
        prefs->micShortcut = shortcut;
        prefs->micPassThrough = pass;
        input.reset(new SdlInputHandler(*prefs, 640, 480));
        input->setWindow(window);
        input->notifyFocusGained();
        input->setMicSender(available ? &mic : nullptr);
        input->setCaptureActive(true);
        keys.clear();
        mouse.clear();
        pads.clear();
    }
    void key(SDL_Scancode scan, bool down, int mods = 0, bool repeat = false, SDL_Keycode sym = 0) {
        SDL_KeyboardEvent e{};
        e.type = down ? SDL_KEYDOWN : SDL_KEYUP;
        e.state = down;
        e.repeat = repeat;
        e.keysym = {scan, sym ? sym : SDL_GetKeyFromScancode(scan), Uint16(mods), 0};
        input->handleKeyEvent(&e);
    }
private slots:
    void initTestCase() {
        QVERIFY(dir.isValid());
        QCoreApplication::setOrganizationName("PttTest");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        for (auto scope : {QSettings::UserScope, QSettings::SystemScope})
            QSettings::setPath(QSettings::IniFormat, scope, dir.path());
        qputenv("SDL_AUDIODRIVER", "dummy");
        qputenv("SDL_VIDEODRIVER", "dummy");
        SDL_SetMainReady();
        QCOMPARE(SDL_Init(SDL_INIT_VIDEO), 0);
        window = SDL_CreateWindow("test", 0, 0, 640, 480, 0);
        QVERIFY(window);
        QCOMPARE(SDL_GetKeyboardFocus(), window);
        prefs = StreamingPreferences::get();
        prefs->streamMicToHost = prefs->micPushToTalk = prefs->absoluteMouseMode = true;
        prefs->multiController = false;
        QVERIFY(mic.start({}, MicAudioSender::Mode::PushToTalk));
    }
    void cleanup() {
        input.reset();
        mic.setTalking(false);
        mic.setMuted(false);
    }
    void cleanupTestCase() {
        mic.stop();
        SDL_DestroyWindow(window);
        SDL_Quit();
    }
    void keyboard() {
        bind("F8", false, false);
        key(SDL_SCANCODE_F8, true);
        key(SDL_SCANCODE_F8, false);
        QCOMPARE(keys.size(), 2);
        for (bool pass : {false, true}) {
            bind("F8", pass);
            int before = frames;
            key(SDL_SCANCODE_F8, true);
            key(SDL_SCANCODE_F8, true, 0, true);
            QTRY_VERIFY_WITH_TIMEOUT(frames > before, 1500);
            input->notifyFocusLost();
            input->notifyFocusGained();
            key(SDL_SCANCODE_F8, true, 0, true);
            key(SDL_SCANCODE_F8, false);
            QVERIFY(!mic.active());
            before = frames;
            QTest::qWait(90);
            QCOMPARE(frames.load(), before);
            QCOMPARE(keys.size(), pass ? 2 : 0);
            bind("Ctrl+Space", pass);
            for (bool ctrlFirst : {false, true}) {
                keys.clear();
                key(SDL_SCANCODE_LCTRL, true, KMOD_LCTRL);
                key(SDL_SCANCODE_SPACE, true, KMOD_LCTRL);
                QVERIFY(mic.active());
                if (ctrlFirst) key(SDL_SCANCODE_LCTRL, false);
                else key(SDL_SCANCODE_SPACE, false, KMOD_LCTRL);
                QVERIFY(!mic.active());
                if (ctrlFirst) key(SDL_SCANCODE_SPACE, false);
                else key(SDL_SCANCODE_LCTRL, false);
                input->raiseAllKeys();
                QCOMPARE(keys.size(), pass ? 4 : 2);
                QCOMPARE(keys.count(32), int(pass));
                QCOMPARE(keys.count(-32), int(pass));
            }
        }
        bind("Ctrl");
        key(SDL_SCANCODE_RCTRL, true, KMOD_RCTRL);
        QVERIFY(mic.active());
        key(SDL_SCANCODE_RCTRL, false);
        QVERIFY(!mic.active() && keys.isEmpty());
    }
    void layoutsAndMute() {
        for (int i = 0; i < 12; ++i) {
            const auto scan = SDL_Scancode(SDL_SCANCODE_F1 + i);
            bind("F" + QString::number(i + 1));
            key(scan, true);
            QVERIFY(mic.active());
            key(scan, false);
            QVERIFY(!mic.active());
        }
        for (const auto name : {"Ctrl+Alt+Shift+B", "Ctrl+Alt+Shift+S", "Ctrl+Alt+Shift+Q", "Ctrl+Alt+Shift+M"})
            QVERIFY(Hotkey::Shortcut(name).reserved());
        QCOMPARE(Hotkey::special(SDLK_z, SDL_SCANCODE_Z, Hotkey::Chord, false, true), Hotkey::KeyComboMax);
        QCOMPARE(Hotkey::special(SDLK_z, SDL_SCANCODE_Z, Hotkey::Chord, true, true), Hotkey::KeyComboUngrabInput);
        QCOMPARE(Hotkey::special(SDLK_b, SDL_SCANCODE_B, Hotkey::Chord, true, false), Hotkey::KeyComboMax);
        bind("Ctrl+Alt+Q");
        key(SDL_SCANCODE_Q, true, KMOD_RALT | KMOD_LCTRL);
        QVERIFY(!mic.active());
        key(SDL_SCANCODE_Q, false);
        bind("Alt");
        key(SDL_SCANCODE_RALT, true, KMOD_RALT | KMOD_MODE);
        QVERIFY(!mic.active());
        key(SDL_SCANCODE_RALT, false);
        key(SDL_SCANCODE_LALT, true, KMOD_LALT);
        QVERIFY(mic.active());
        key(SDL_SCANCODE_LALT, false);
        bind("V");
        key(SDL_SCANCODE_SEMICOLON, true, 0, false, 0xe7); // ABNT2 cedilla
        QVERIFY(!mic.active());
        key(SDL_SCANCODE_SEMICOLON, false);
        key(SDL_SCANCODE_V, true);
        QVERIFY(mic.active());
        auto mute = [&] {
            key(SDL_SCANCODE_B, true, KMOD_LCTRL | KMOD_LALT | KMOD_LSHIFT);
            key(SDL_SCANCODE_B, false);
        };
        mute();
        QVERIFY(mic.muted() && !mic.active());
        mute();
        key(SDL_SCANCODE_V, true, 0, true);
        QVERIFY(!mic.muted() && !mic.active());
        key(SDL_SCANCODE_V, false);
        input->notifyFocusLost();
        key(SDL_SCANCODE_V, true);
        input->notifyFocusGained();
        QVERIFY(!mic.active());
        key(SDL_SCANCODE_V, false);
        key(SDL_SCANCODE_V, true);
        QVERIFY(mic.active());
        input->setMicSender(nullptr);
        QVERIFY(!mic.active());
    }
    void conflicts() {
        bind("B");
        const int chord = KMOD_LCTRL | KMOD_LALT | KMOD_LSHIFT;
        key(SDL_SCANCODE_B, true, KMOD_RALT | KMOD_LCTRL);
        QVERIFY(!mic.active());
        key(SDL_SCANCODE_B, false);
        key(SDL_SCANCODE_B, true, KMOD_LSHIFT);
        QVERIFY(!mic.active());
        key(SDL_SCANCODE_B, false);
        key(SDL_SCANCODE_B, true);
        QVERIFY(mic.active());
        key(SDL_SCANCODE_M, true, chord, false, SDLK_b);
        QVERIFY(mic.muted() && !mic.active());
        key(SDL_SCANCODE_M, true, chord, true, SDLK_b);
        QVERIFY(mic.muted());
        key(SDL_SCANCODE_M, false);
        key(SDL_SCANCODE_B, false);
        key(SDL_SCANCODE_B, true, chord, false, 0xe7);
        QVERIFY(!mic.muted() && !mic.active());
        key(SDL_SCANCODE_B, false);
        key(SDL_SCANCODE_B, true);
        QVERIFY(mic.active());
        key(SDL_SCANCODE_B, false);
        QCOMPARE(keys.size(), 4);
    }
    void mouseButtons() {
        for (int button : {SDL_BUTTON_X1, SDL_BUTTON_X2}) {
            for (bool pass : {false, true}) {
                bind(QString("Mouse:%1").arg(button), pass);
                SDL_MouseButtonEvent e{};
                e.button = button;
                e.state = SDL_PRESSED;
                e.which = SDL_TOUCH_MOUSEID;
                input->handleMouseButtonEvent(&e);
                QVERIFY(!mic.active());
                e.which = 0;
                input->handleMouseButtonEvent(&e);
                QVERIFY(mic.active());
                const int before = frames;
                QTRY_VERIFY_WITH_TIMEOUT(frames > before, 1500);
                if (button == SDL_BUTTON_X2) {
                    input->notifyFocusLost();
                    input->notifyFocusGained();
                    QVERIFY(!mic.active());
                }
                e.state = SDL_RELEASED;
                input->handleMouseButtonEvent(&e);
                QVERIFY(!mic.active());
                QCOMPARE(mouse.size(), pass ? 2 : 0);
            }
        }
    }
    void controller() {
        prefs->swapFaceButtons = true;
        for (bool pass : {false, true}) {
            bind("Pad:a", pass);
            auto attach = [&] {
                SDL_ControllerDeviceEvent e{};
                e.type = SDL_CONTROLLERDEVICEADDED;
                e.which = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 15, 0);
                input->handleControllerDeviceEvent(&e);
                return SDL_JoystickGetDeviceInstanceID(e.which);
            };
            auto a = attach(), b = attach();
            QVERIFY(a >= 0 && b >= 0 && a != b);
            auto press = [&](int id, bool down, int button = SDL_CONTROLLER_BUTTON_A) {
                SDL_ControllerButtonEvent e{};
                e.which = id;
                e.button = button;
                e.state = down;
                input->handleControllerButtonEvent(&e);
            };
            press(a, true);
            QVERIFY(mic.active());
            const int before = frames;
            QTRY_VERIFY_WITH_TIMEOUT(frames > before, 1500);
            QCOMPARE(pads.size(), pass ? 1 : 0);
            press(b, true);
            press(b, false);
            QVERIFY(mic.active());
            press(b, true, SDL_CONTROLLER_BUTTON_Y);
            QCOMPARE(pads.last(), X_FLAG | (pass ? B_FLAG : 0));
            SDL_ControllerAxisEvent axis{};
            axis.which = a;
            axis.value = 20000;
            input->handleControllerAxisEvent(&axis);
            QCOMPARE(pads.last(), X_FLAG | (pass ? B_FLAG : 0));
            SDL_ControllerDeviceEvent remove{};
            remove.type = SDL_CONTROLLERDEVICEREMOVED;
            remove.which = a;
            input->handleControllerDeviceEvent(&remove);
            QVERIFY(!mic.active());
            auto c = attach();
            QVERIFY(!mic.active());
            press(c, true);
            QVERIFY(mic.active());
            input->notifyFocusLost();
            input->notifyFocusGained();
            QVERIFY(!mic.active());
            press(c, false);
            QVERIFY(!mic.active());
        }
    }
    void openMode() {
        mic.stop();
        QVERIFY(mic.start());
        bind("F8");
        key(SDL_SCANCODE_F8, true);
        key(SDL_SCANCODE_F8, false);
        input->notifyFocusLost();
        QVERIFY(mic.active());
        QCOMPARE(keys.size(), 2);
        key(SDL_SCANCODE_B, true, KMOD_LCTRL | KMOD_LALT | KMOD_LSHIFT);
        QVERIFY(mic.muted());
    }
};

QTEST_GUILESS_MAIN(PttTests)
#include "tst_ptt.moc"
