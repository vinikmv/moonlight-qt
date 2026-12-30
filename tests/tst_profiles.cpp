#include <QtTest>
#include "settings/streamingpreferences.h"

class ProfileTests : public QObject
{
    Q_OBJECT
private slots:
    void profiles()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QCoreApplication::setOrganizationName("MoonlightTest");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.path());
        QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, dir.path());

        auto prefs = StreamingPreferences::get();
        QVERIFY(!prefs->streamMicToHost);
        QVERIFY(!prefs->micPushToTalk);
        QSettings legacy;
        legacy.setValue("micpushtotalk", true);
        prefs->reload();
        QVERIFY(prefs->micPushToTalk);
        QCOMPARE(prefs->micShortcut, QString("F8"));
        QVERIFY(!prefs->micPassThrough);
        prefs->micShortcut = "Ctrl+Space";
        prefs->micPassThrough = true;
        prefs->save();
        prefs->micShortcut = "F8";
        prefs->reload();
        QCOMPARE(prefs->micShortcut, QString("Ctrl+Space"));
        QVERIFY(prefs->micPassThrough);
        for (const auto invalid : {"", "BadKey", "Pad:777", "Mouse:1", "Ctrl+Alt+Shift+B"}) {
            legacy.setValue("micshortcut", invalid);
            prefs->reload();
            QCOMPARE(prefs->micShortcut, QString("F8"));
            QVERIFY(prefs->micShortcutCorrected);
            QVERIFY(prefs->micPushToTalk && prefs->micPassThrough);
        }
        prefs->streamMicToHost = true;
        prefs->micCaptureDevice = "Test device";
        prefs->enableHdr = true;
        prefs->fps = 60;
        prefs->bitrateKbps = 20000;
        QCOMPARE(prefs->fpsMode, 0);
        prefs->fpsMode = 2;
        prefs->save();

        prefs->saveAppVideoOverrides("pc1", 7, {{"resolution", QSize(2560, 1440)},
                                                 {"fps", 120}, {"hdr", false}});
        prefs->streamMicToHost = false;
        prefs->micPushToTalk = false;
        prefs->micCaptureDevice.clear();
        prefs->reload();
        QVERIFY(prefs->streamMicToHost);
        QVERIFY(prefs->micPushToTalk);
        QCOMPARE(prefs->micCaptureDevice, QString("Test device"));
        QCOMPARE(prefs->fpsMode, 2);
        QCOMPARE(prefs->videoSettingsForApp("pc1", 7, 144).fps, 120);
        QCOMPARE(prefs->videoSettingsForApp("pc1", 8, 120).fps, 116);
        QCOMPARE(prefs->videoSettingsForApp("pc1", 8, 144).fps, 138);
        QCOMPARE(prefs->videoSettingsForApp(QString(), 7, 144).fps, 60);
        QCOMPARE(prefs->videoSettingsForApp("pc1", 8, 0).fps, 60);
        prefs->fpsMode = 1;
        QCOMPARE(prefs->videoSettingsForApp("pc1", 8, 144).fps, 144);
        prefs->autoAdjustBitrate = false;
        QCOMPARE(prefs->videoSettingsForApp("pc1", 8, 144).bitrateKbps, 20000);
        prefs->bitrateKbps = 35000;
        const auto game = prefs->videoSettingsForApp("pc1", 7);
        QCOMPARE(game.resolution, QSize(2560, 1440));
        QCOMPARE(game.fps, 120);
        QVERIFY(!game.hdr);
        QCOMPARE(game.bitrateKbps, 35000);
        QVERIFY(!game.bitrateOverridden);
        QCOMPARE(prefs->videoSettingsForApp("pc2", 7).fps, 60);
        QCOMPARE(prefs->videoSettingsForApp("pc1", 8).fps, 60);
        QVERIFY(prefs->videoSettingsForApp(QString(), 7).hdr);

        prefs->saveAppVideoOverrides("pc1", 7, {{"bitrateKbps", 150000}});
        QVERIFY(prefs->videoSettingsForApp("pc1", 7).bitrateOverridden);
        prefs->saveAppVideoOverrides("pc1", 7, {{"bitrateKbps", 150001}, {"fps", 9},
                {"resolution", QSize(0, 9000)}, {"hdr", "true"}, {"streammic", false}});
        QVERIFY(prefs->appVideoOverrides("pc1", 7).isEmpty());
        prefs->unlockBitrate = true;
        prefs->saveAppVideoOverrides("pc1", 7, {{"bitrateKbps", 500000}});
        QCOMPARE(prefs->videoSettingsForApp("pc1", 7).bitrateKbps, 500000);
        prefs->unlockBitrate = false;
        QCOMPARE(prefs->videoSettingsForApp("pc1", 7).bitrateKbps, 35000);
        prefs->saveAppVideoOverrides("pc1", 7, {});
        prefs->unlockBitrate = true;
        QVERIFY(prefs->appVideoOverrides("pc1", 7).isEmpty());
    }
};

QTEST_GUILESS_MAIN(ProfileTests)
#include "tst_profiles.moc"
