#include <QtTest>
#include <QFontDatabase>
#include <QQuickView>
#include <QQuickItem>
#include <QQuickStyle>
#include "gui/sdlgamepadkeynavigation.h"
#include "gui/microphonepreview.h"
#include "settings/mappingmanager.h"
#include <Limelight.h>
#include "streaming/input/shortcut.h"
#ifdef Q_OS_WIN
#include "streaming/video/overlaymanager.h"
#include "path.h"
QByteArray Path::readDataFile(QString name) {
    QFile font(QFINDTESTDATA("../app/" + name));
    return font.open(QIODevice::ReadOnly) ? font.readAll() : QByteArray();
}
#endif

static std::atomic<int> sent{0};
int LiSendMicAudioFrame(const unsigned char*, int, uint16_t) { ++sent; return 0; }
MappingManager::MappingManager() = default;
void MappingManager::applyMappings() {}

class PttUiTests : public QObject
{
    Q_OBJECT
    QTemporaryDir dir;
    QTranslator pt;
    QQuickView view;
    SdlGamepadKeyNavigation* nav;
    StreamingPreferences* prefs;

    QQuickItem* item(QString text) {
        for (auto child : view.rootObject()->findChildren<QQuickItem*>())
            if (child->property("text").toString() == text) return child;
        return nullptr;
    }
    void click(QString text) {
        auto button = item(text);
        QVERIFY2(button && button->isVisible() && button->isEnabled(), qPrintable(text));
        QTest::mouseClick(&view, Qt::LeftButton, {}, button->mapToScene({12, 14}).toPoint());
    }
    void screenshot(QString name) {
        QTest::qWait(300);
        auto root = view.rootObject();
        QVERIFY(root->implicitHeight() < 720);
        QVERIFY(view.grabWindow().copy(0, 0, 596, qCeil(root->implicitHeight())).save(name + ".png"));
    }
private slots:
    void initTestCase() {
        QVERIFY(dir.isValid());
        QCoreApplication::setOrganizationName("PttTest");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        for (auto scope : {QSettings::UserScope, QSettings::SystemScope})
            QSettings::setPath(QSettings::IniFormat, scope, dir.path());
        SDL_SetMainReady();
        QCOMPARE(SDL_Init(SDL_INIT_VIDEO), 0);
        prefs = StreamingPreferences::get(view.engine());
        prefs->streamMicToHost = prefs->micPushToTalk = prefs->swapFaceButtons = true;
        nav = new SdlGamepadKeyNavigation(prefs);
        nav->setParent(this);
        nav->enable();
        nav->setUiNavMode(true);
        qmlRegisterSingletonInstance("StreamingPreferences", 1, 0, "StreamingPreferences", prefs);
        qmlRegisterSingletonInstance("SdlGamepadKeyNavigation", 1, 0, "SdlGamepadKeyNavigation", nav);
        qmlRegisterType<MicrophonePreview>("StreamingPreferences", 1, 0, "MicrophonePreview");
        view.setColor("#303030");
        view.setResizeMode(QQuickView::SizeRootObjectToView);
        view.resize(596, 720);
        view.show();
        view.requestActivate();
        QTRY_VERIFY(view.isActive());
        nav->notifyWindowFocus(true);
        const auto old = qEnvironmentVariable("V4_SOURCE");
        if (!old.isEmpty()) {
            QVERIFY(pt.load(old + "/app/languages/qml_pt_BR.qm"));
            qApp->installTranslator(&pt);
            view.setSource(QUrl::fromLocalFile(old + "/app/gui/MicrophoneControls.qml"));
            QVERIFY(view.rootObject());
            screenshot("v4");
            qApp->removeTranslator(&pt);
        }
        QVERIFY(pt.load(QFINDTESTDATA("../app/languages/qml_pt_BR.qm")));
        qApp->installTranslator(&pt);
        view.setSource(QUrl::fromLocalFile(QFINDTESTDATA("../app/gui/MicrophoneControls.qml")));
        QVERIFY(view.rootObject());
        QTest::qWait(250);
    }
    void edit() {
        auto root = view.rootObject();
        click("Testar microfone (10 s)");
        QTRY_VERIFY(item("Parar teste"));
        click("Alterar");
        QVERIFY(root->property("learning").toBool());
        QVERIFY(item("Testar microfone (10 s)"));
        screenshot("capture");
        QKeyEvent repeat(QEvent::KeyPress, Qt::Key_G, Qt::NoModifier, {}, true);
        QCoreApplication::sendEvent(&view, &repeat);
        QVERIFY(root->property("learning").toBool());
        QTest::keyClick(&view, Qt::Key_B, Qt::ControlModifier | Qt::AltModifier | Qt::ShiftModifier);
        QVERIFY(root->property("learning").toBool());
        QVERIFY(root->property("warning").toString().contains("Moonlight"));
        screenshot("conflict");
        QTest::keyClick(&view, Qt::Key_Escape);
        QCOMPARE(prefs->micShortcut, "F8");
        QVERIFY(!root->property("learning").toBool());
        click("Alterar");
        QTest::keyClick(&view, Qt::Key_Space, Qt::ControlModifier);
        QCOMPARE(prefs->micShortcut, "Ctrl+Space");
        QCOMPARE(root->property("shortcut").toString(), QString::fromUtf8("Ctrl+Espaço"));
        screenshot("v41");
        click("Alterar");
        click("Cancelar (Esc)");
        QCOMPARE(prefs->micShortcut, "Ctrl+Space");
        click("Alterar");
        QTest::mouseClick(&view, Qt::ForwardButton, {}, {200, 70});
        QCOMPARE(prefs->micShortcut, "Mouse:5");
        screenshot("mouse");
        click("Alterar");
        QTest::mouseClick(&view, Qt::BackButton, {}, {200, 70});
        QCOMPARE(prefs->micShortcut, "Mouse:4");
        click("Alterar");
        QTest::keyClick(&view, Qt::Key_Control);
        QCOMPARE(prefs->micShortcut, "Ctrl");
        click("Alterar");
        QTest::keyClick(&view, Qt::Key_Alt);
        QCOMPARE(prefs->micShortcut, "Alt");
        click("Alterar");
        nav->notifyWindowFocus(false);
        QVERIFY(!root->property("learning").toBool());
        nav->notifyWindowFocus(true);
        QTest::qWait(100);
        click("Alterar");
        SDL_Event event{};
        event.type = SDL_CONTROLLERBUTTONDOWN;
        event.cbutton.which = 42;
        event.cbutton.button = SDL_CONTROLLER_BUTTON_A;
        QCOMPARE(SDL_PushEvent(&event), 1);
        event.type = SDL_CONTROLLERBUTTONUP;
        QCOMPARE(SDL_PushEvent(&event), 1);
        QTRY_COMPARE(prefs->micShortcut, "Pad:a");
        screenshot("pad");
        QVERIFY(!root->property("learning").toBool());
        auto focused = view.activeFocusItem();
        event.type = SDL_CONTROLLERBUTTONDOWN;
        event.cbutton.button = SDL_CONTROLLER_BUTTON_DPAD_DOWN;
        QCOMPARE(SDL_PushEvent(&event), 1);
        event.type = SDL_CONTROLLERBUTTONUP;
        QCOMPARE(SDL_PushEvent(&event), 1);
        QTRY_VERIFY(view.activeFocusItem() != focused);
        click("Enviar a entrada também para o jogo");
        screenshot("forward");
        click("Restaurar F8");
        QVERIFY(prefs->micPassThrough && prefs->micPushToTalk);
        QCOMPARE(prefs->micShortcut, "F8");
        prefs->save();
        prefs->reload();
        QCOMPARE(prefs->micShortcut, "F8");
        QVERIFY(prefs->micPassThrough && prefs->micPushToTalk);
    }
#ifdef Q_OS_WIN
    void indicatorPreference() {
        const auto label = QStringLiteral("Exibir indicador do microfone durante a transmissão");
        QVERIFY(!prefs->showMicOverlay);
        click(label);
        QVERIFY(prefs->showMicOverlay);
        prefs->save();
        prefs->showMicOverlay = false;
        prefs->reload();
        QVERIFY(prefs->showMicOverlay);
        screenshot("indicator-enabled");
        click("Segurar para falar");
        QVERIFY(!prefs->micPushToTalk);
        click(label);
        QVERIFY(!prefs->showMicOverlay);
        screenshot("indicator-hidden");
        click("Segurar para falar");
    }
    void indicator() {
        struct Renderer : Overlay::IOverlayRenderer {
            void notifyOverlayUpdated(Overlay::OverlayType) override {}
        } renderer;
        Overlay::OverlayManager overlay;
        overlay.setOverlayRenderer(&renderer);
        const auto type = Overlay::OverlayMic;
        for (const QString& key : {"Ctrl+Space", "Ctrl+Alt+Shift+PageDown", "Pad:rightshoulder"}) {
            const auto prompt = Hotkey::holdPrompt(key);
            QCOMPARE(QString::fromUtf8(prompt), "SEGURE " + prefs->shortcutLabel(key).replace(QChar(0xe7), 'c'));
            QVERIFY(prompt.isValidUtf8());
            auto text = "MIC " + prompt + " [..........]";
            if (key != "Ctrl+Space") text += "\nSent: 4294967295  Errors: 4294967295";
            QVERIFY(text.size() < 160);
            overlay.updateOverlayText(type, text);
            overlay.setOverlayState(type, true);
            auto surface = overlay.getUpdatedOverlaySurface(type);
            QVERIFY(surface);
            QVERIFY(surface->w <= 1024 && surface->h < 720);
            auto rgb = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_RGBA32, 0);
            QVERIFY(rgb);
            QImage image(static_cast<uchar*>(rgb->pixels), rgb->w, rgb->h, rgb->pitch, QImage::Format_RGBA8888);
            QVERIFY(image.save(key.startsWith("Pad:") ? "pad-overlay.png" : key + ".png"));
            SDL_FreeSurface(rgb);
            SDL_FreeSurface(surface);
        }
    }
#endif
    void preview() {
        prefs->micCaptureDevice = "missing microphone";
        click("Testar microfone (10 s)");
        QVERIFY(view.rootObject()->property("failed").toBool());
        prefs->micCaptureDevice.clear();
        click("Testar microfone (10 s)");
        QVERIFY(item("Parar teste"));
        QTRY_VERIFY_WITH_TIMEOUT(item("Testar microfone (10 s)"), 11500);
        QCOMPARE(sent.load(), 0);
    }
    void cleanupTestCase() {
        nav->disable();
        SDL_Quit();
    }
};

int main(int argc, char** argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QT_QUICK_BACKEND", "software");
    qputenv("QT_QUICK_CONTROLS_MATERIAL_THEME", "Dark");
    qputenv("QT_QUICK_CONTROLS_MATERIAL_ACCENT", "Purple");
    qputenv("QT_QUICK_CONTROLS_MATERIAL_VARIANT", "Dense");
    qputenv("SDL_AUDIODRIVER", "dummy");
    qputenv("SDL_VIDEODRIVER", "dummy");
    qputenv("QT_QPA_FONTDIR", QDir::currentPath().toUtf8());
    QGuiApplication app(argc, argv);
#ifdef Q_OS_WIN
    const auto fonts = qEnvironmentVariable("WINDIR") + "/Fonts/";
    QFontDatabase::addApplicationFont(fonts + "segoeui.ttf");
    QFontDatabase::addApplicationFont(fonts + "segoeuib.ttf");
    app.setFont(QFont("Segoe UI", 10));
#endif
    QQuickStyle::setStyle("Material");
    PttUiTests test;
    return QTest::qExec(&test, argc, argv);
}
#include "tst_pttui.moc"
