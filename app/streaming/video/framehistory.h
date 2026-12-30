#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

// One sample per completed render call. This is not a physical scanout timestamp.
struct FrameHistory {
    static constexpr unsigned Capacity = 240;
    struct Sample { uint32_t intervalUs, queueUs; };
    struct Peaks { uint32_t p95, p99; };
    unsigned count = 0;

    void observe(uint64_t now, uint64_t queueUs)
    {
        if (!last || now <= last || now - last >= 1000000) {
            count = 0;
        }
        else {
            samples[next] = {uint32_t(now - last), uint32_t(std::min<uint64_t>(queueUs, UINT32_MAX))};
            next = (next + 1) % Capacity;
            if (count < Capacity) ++count;
        }
        last = now;
    }

    Sample recent(unsigned age) const { return samples[(next + Capacity - 1 - age) % Capacity]; }

    Peaks percentiles() const
    {
        if (count < 100) return {};
        std::array<uint32_t, Capacity> values;
        for (unsigned i = 0; i < count; ++i) values[i] = recent(i).intervalUs;
        std::sort(values.begin(), values.begin() + count);
        return {values[(count * 95 - 1) / 100], values[(count * 99 - 1) / 100]};
    }

private:
    std::array<Sample, Capacity> samples{};
    unsigned next = 0;
    uint64_t last = 0;
};

// A short queue in any of the previous half-second's samples permits extra buffering.
class QueueHistory {
public:
    bool wasShort(bool shortNow, int window)
    {
        const bool result = remaining > 0;
        if (shortNow) remaining = window;
        else if (remaining) --remaining;
        return result;
    }
private:
    int remaining = 0;
};
