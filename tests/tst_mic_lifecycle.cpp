#include <QtTest>

// SDL_compat.h must come before SDL.h inclusions via other paths.
#include "../app/SDL_compat.h"
#include "../app/streaming/audio/MicAudioSender.h"
#include <Limelight.h>

static std::atomic<int> sentFrames{0};
static std::atomic<bool> validFrames{true};

extern "C" int LiSendMicAudioFrame(const unsigned char* data, int length, uint16_t sequence)
{
    if (sequence != sentFrames.load() || !data || length <= 0 || length > 1500 ||
        opus_packet_get_nb_channels(data) != 1 ||
        opus_packet_get_nb_samples(data, length, 48000) != 960) {
        validFrames = false;
    }
    ++sentFrames;
    return 0;
}

class TstMicLifecycle : public QObject
{
    Q_OBJECT

private slots:
    // -----------------------------------------------------------------------
    // Construct and immediately destruct — no crash, no leak, no hang.
    // -----------------------------------------------------------------------
    void test_constructDestruct()
    {
        MicAudioSender sender;
        // Destructor runs here — must not hang, assert, or crash.
    }

    // -----------------------------------------------------------------------
    // stop() called before start() must be a no-op.
    // -----------------------------------------------------------------------
    void test_stopBeforeStart()
    {
        MicAudioSender sender;
        sender.stop();
    }

    void test_startStop()
    {
        SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
        MicAudioSender sender;
        QVERIFY(!sender.start("missing capture device"));
        QCOMPARE(sentFrames.load(), 0);

        for (int session = 0; session < 2; ++session) {
            sentFrames = 0;
            QVERIFY(sender.start());
            QTRY_VERIFY_WITH_TIMEOUT(sentFrames.load() >= 3, 2000);
            sender.stop();
            const int count = sentFrames.load();
            sender.stop();
            QTest::qWait(100);
            QCOMPARE(sentFrames.load(), count);
            QVERIFY(validFrames.load());
        }
    }
};

int runMicLifecycleTests(int argc, char** argv)
{
    TstMicLifecycle test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_mic_lifecycle.moc"
