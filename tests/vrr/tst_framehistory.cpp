#include "../../app/streaming/video/framehistory.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>

int main()
{
    FrameHistory history;
    history.observe(1000, 200);
    assert(history.count == 0);
    uint64_t now = 1000;
    for (int i = 1; i <= 100; ++i) {
        now += i * 100;
        history.observe(now, 200);
    }
    auto peaks = history.percentiles();
    assert(peaks.p95 == 9500 && peaks.p99 == 9900);
    for (int i = 0; i < 300; ++i) history.observe(now += 16667, i);
    assert(history.count == FrameHistory::Capacity);
    assert(history.recent(0).queueUs == 299 && history.recent(1).queueUs == 298);
    assert(history.percentiles().p99 == 16667);
    history.observe(now + 2000000, 500);
    assert(history.count == 0);

    QueueHistory queue;
    assert(!queue.wasShort(true, 2));
    assert(queue.wasShort(false, 2));
    assert(queue.wasShort(false, 2));
    assert(!queue.wasShort(false, 2));
}
