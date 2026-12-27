#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace volt::ui
{
// The front plate as rendered pictures (tools/skin): one plate per page with everything that never moves, and the parts that
// do: the cap of a fader, a knob whose place depends on the chosen effect, and the two sizes of a lit lamp. All texts, the
// pointers of the knobs and the displays are drawn by the components. One copy is shared by all open windows.
class Skin
{
public:
    enum Plate { Synth, Mod, Fx };
    enum Part { FaderCap, LooseKnob, Lamp, SmallLamp };
    Skin();
    void drawPlate (juce::Graphics&, Plate);
    void drawPart (juce::Graphics&, Part, juce::Point<float> centre);

private:
    struct Picture { juce::Image full, scaled; int pixels = 0; };
    static juce::Image shrink (const juce::Image&, int w, int h);
    std::array<Picture, 3> plates;
    std::array<juce::Image, 4> parts;
};

// Where things are on the plate; the same numbers as in tools/skin/layout.py.
namespace place
{
using R = juce::Rectangle<int>;
using P = juce::Point<int>;
constexpr int kWidth = 1240, kHeight = 800;
const R name { 250, 22, 470, 46 }, previous { 730, 24, 40, 42 }, next { 778, 24, 40, 42 }, output { 760, 630, 250, 110 };
inline R head (int i) { return { 838 + i * 93, 24, 85, 42 }; }              // Synth, Mod, Effects, Save
inline P macro (int i) { return { 108 + 180 * i, 676 }; }
const P level { 1112, 676 };
constexpr int kMacro = 96, kLarge = 76, kSmall = 38, kLoose = 62;           // diameters
inline int row (int i) { return i == 0 ? 92 : 282; }                        // the two upper rows
inline R wide (int i) { return { 36, row (i) + 22, 236, 132 }; }            // displays on the left
// Synth
inline P position (int osc) { return { 328, row (osc) + 72 }; }
inline P oscKnob (int osc, int line, int i) { return { 408 + i * 62, row (osc) + (line == 0 ? 38 : 118) }; }
inline R stringKey (int osc) { return { 566, row (osc) + 104, 62, 28 }; }
const R filter { 640, 114, 236, 132 }, envelope { 640, 304, 236, 132 }, voice { 1112, 490, 92, 86 };
const P cutoff { 938, 164 };
inline P filterKnob (int line, int i) { return { 1022 + i * 74, line == 0 ? 130 : 210 }; }
inline R fader (int i) { return { 918 + 46 * i, 296, 0, 104 }; }            // x of the slot, its top and height
inline R envelopeKey (int i) { return { 1112, 302 + 34 * i, 92, 28 }; }
inline R lfo (int i) { return { i == 0 ? 36 : 290, 496, 110, 72 }; }
inline P lfoKnob (int lfo, int i) { return { (lfo == 0 ? 36 : 290) + (i == 0 ? 146 : 208), 516 }; }
inline P stripKnob (int i) { return { 566 + i * 57, 516 }; }
// Mod
inline P modKnob (int lfo, int i) { return { i == 0 ? 334 : 444, row (lfo) + 76 }; }
inline R modKey (int lfo, int i) { return { 506, row (lfo) + (i == 0 ? 38 : 78), 104, 30 }; }
const R modEnvelope { 36, 496, 236, 86 }, matrix { 640, 114, 564, 468 };
inline R modFader (int i) { return { 326 + 62 * i, 478, 0, 86 }; }
// Effects
const R effects { 36, 92, 1168, 276 };
inline R effectKey (int i) { return { 38 + 117 * i, 386, 111, 40 }; }
constexpr int kLooseY = 496, kLooseStep = 145;
}
} // namespace volt::ui
