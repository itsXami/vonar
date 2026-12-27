#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <atomic>

namespace volt
{
// One cycle of a drawn LFO, -1 to +1.
struct LfoTable
{
    static constexpr int kSize = 1024;
    std::array<float, kSize + 1> v {};

    float read (float phase) const noexcept
    {
        const float p = juce::jlimit (0.0f, 1.0f, phase) * (float) kSize;
        const int i = std::min ((int) p, kSize - 1);
        return v[(size_t) i] + (p - (float) i) * (v[(size_t) i + 1] - v[(size_t) i]);
    }
};

// Hands the newest table to the audio thread, which never waits and never copies: three tables, one being written, one ready,
// one in use.
class LfoTableBox
{
public:
    void write (const LfoTable& t) noexcept
    {
        const juce::SpinLock::ScopedLockType lock (writers);   // only between writers, never on the audio thread
        slots[(size_t) back] = t;
        back = ready.exchange (back | kNew, std::memory_order_acq_rel) & 3;
    }
    const LfoTable& read() noexcept                            // audio thread; valid until the next call
    {
        if ((ready.load (std::memory_order_relaxed) & kNew) != 0) front = ready.exchange (front, std::memory_order_acq_rel) & 3;
        return slots[(size_t) front];
    }

private:
    static constexpr int kNew = 4;
    std::array<LfoTable, 3> slots {};
    std::atomic<int> ready { 1 };
    int back = 0, front = 2;
    juce::SpinLock writers;
};
} // namespace volt
