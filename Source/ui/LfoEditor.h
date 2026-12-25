#pragma once

#include "Controls.h"
#include "../LfoCurve.h"
#include "../PresetManager.h"

namespace volt::ui
{
void drawCurve (juce::Graphics&, const LfoCurve&, juce::Rectangle<float> area, juce::Colour, float thickness, float fill);

// What was drawn before, for one LFO. Kept by the window, so closing the editor does not lose it; another preset does.
struct CurveHistory { std::vector<juce::String> undo, redo; juce::String now; };

// The drawn shape of an LFO, large, over the middle of the window.
class LfoEditor final : public juce::Component
{
public:
    LfoEditor (State&, std::array<CurveHistory, 2>&, int lfo);
    std::function<void()> onClose;
    std::function<float (int)> phase;         // where the LFO is now, below 0 while nothing sounds
    void setLfo (int);
    int getLfo() const noexcept { return lfo; }
    void refresh();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override {}   // clicks do not fall through to the plate

private:
    class Graph final : public juce::Component
    {
    public:
        explicit Graph (LfoEditor& e) : owner (e) {}
        void paint (juce::Graphics&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override { point = bend = -1; repaint(); }
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        juce::Point<float> at (float x, float y) const { const auto r = inner(); return { r.getX() + x * r.getWidth(), r.getBottom() - y * r.getHeight() }; }
        float play = -1.0f;
        int point = -1, bend = -1;            // under the mouse, or being dragged
    private:
        juce::Rectangle<float> inner() const { return getLocalBounds().toFloat().reduced (10, 14); }
        juce::Point<float> middle (int piece) const;
        bool canBend (int piece) const;
        void find (juce::Point<float>);
        float snapped (float x, bool free) const;
        LfoEditor& owner;
        bool dragging = false, justAdded = false;
        juce::String before;
    };
    class Tile final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        Tile (const LfoCurve::Shape& s, std::function<void()> f) : name (s.name), press (std::move (f)) { curve.points = s.points; setTitle (name); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) press(); }
        void mouseEnter (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
    private:
        juce::String name;
        LfoCurve curve;
        std::function<void()> press;
    };

    bool isDrawn() const { return plainValue (state, Lfo1_Drawn + lfo) >= 0.5f; }
    int first() const { return Lfo1_Shape + lfo * kLfoParamCount; }
    void store();                             // the curve goes to the sound
    void keep (const juce::String& before);   // one step for Undo
    void step (std::vector<juce::String>& from, std::vector<juce::String>& to);
    void toggle (int param);
    void showGrids();

    State& state;
    std::array<CurveHistory, 2>& history;
    int lfo = 0, grid = 16;
    bool shownDrawn = false, shownOn = true;
    LfoCurve curve;
    Graph graph { *this };
    TextButton one { "LFO 1" }, two { "LFO 2" }, onOff { "On" }, undo { "Undo" }, redo { "Redo" }, clear { "Clear" }, close { "Close" };
    TextButton gridKey { {} }, sync { "Sync" }, retrigger { "Retrigger" }, once { "Once" };
    std::vector<std::unique_ptr<Tile>> tiles;
    ValueField rate, depth;
};
} // namespace volt::ui
