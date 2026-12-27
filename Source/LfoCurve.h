#pragma once

#include <juce_core/juce_core.h>
#include "dsp/LfoTable.h"
#include <vector>

namespace volt
{
// A drawn LFO shape: points from x = 0 to x = 1 joined by straight or bent lines. Height 0 to 1 is the full way of the LFO,
// from -1 to +1. Two points at the same x make a step. Only used on the message thread; the sound gets a finished table.
struct LfoCurve
{
    struct Point { float x = 0.0f, y = 0.5f, bend = 0.0f; };   // bend: of the line to the next point
    static constexpr int kMaxPoints = 64;
    static constexpr float kMaxBend = 10.0f;

    std::vector<Point> points { { 0.0f, 1.0f }, { 1.0f, 0.0f } };

    static float bent (float u, float bend) noexcept;          // 0..1 -> 0..1
    static float bendThrough (float middle) noexcept;          // the bend whose line is at `middle` half way
    float valueAt (float x) const noexcept;                    // at a step: the value after it
    int add (float x, float y);                                // the index of the new point, -1 when there are too many
    bool remove (int index);                                   // not the first and the last one
    void move (int index, float x, float y);                   // stays between its neighbours
    LfoTable table() const;

    juce::String toString() const;                             // "x,y,bend;x,y,bend;..."
    static bool fromString (const juce::String&, LfoCurve&);

    struct Shape { const char* name; std::vector<Point> points; };
    static const std::vector<Shape>& shapes();
};
} // namespace volt
