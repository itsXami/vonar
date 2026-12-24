#pragma once

#include "Controls.h"
#include "../Params.h"

namespace volt::ui
{
// The effects page. The display shows the graph of the chosen effect (EQ, Filter, Reverb and Compressor have points to drag)
// and below it the whole chain in the order of the sound. Under the display there is a key for every place in the chain and
// the knobs of the chosen effect.

// Colour of each effect (fx::Id order).
juce::Colour fxColour (int effect);

// Live graph of one effect. Reads the parameters straight from the state; points change them with host gestures.
class FxGraph final : public juce::Component
{
public:
    FxGraph (juce::AudioProcessorValueTreeState& state, int effect, bool mini);
    void paint (juce::Graphics&) override;
    void refresh();   // repaint when a parameter it shows has changed
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    struct Handle { int xParam = -1, yParam = -1; juce::String name; };
    std::vector<Handle> handles() const;                    // the draggable points of this graph
    juce::Point<float> handlePosition (int index) const;    // in component coordinates (also used by the tests)
    void dragHandleTo (int index, juce::Point<float> pos);  // move a point (as a mouse drag would)
    std::function<void()> onTouch;                          // before a point is moved

private:
    float get (int param) const;
    void setParam (int param, float value);
    juce::Rectangle<float> plotArea() const;
    float xOfHz (float hz) const;
    float hzOfX (float x) const;
    int hitHandle (juce::Point<float> p) const;
    juce::String valueTag (int index) const;
    juce::Path curvePath() const;

    juce::AudioProcessorValueTreeState& state;
    const int effect;
    const bool mini;
    std::vector<float> lastValues;
    std::vector<int> watched;
    int active = -1, hover = -1;
    juce::Point<float> dragStart;
    float startY = 0.0f;
};

class FxRack;

// The key below one place of the chain.
class EffectKey final : public Key
{
public:
    EffectKey (FxRack&, int slot);
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
private:
    FxRack& rack;
    int slot, held = -1;
    bool moved = false;
};

// One effect in the chain of the display.
class EffectSlot final : public juce::Component, public juce::SettableTooltipClient
{
public:
    EffectSlot (FxRack&, State&, int effect);
    void setChosen (bool c) { if (c != chosen) { chosen = c; repaint(); } }
    void resized() override { mini.setBounds (getLocalBounds().withSizeKeepingCentre (72, 46)); mini.setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    const int effect;
private:
    FxRack& rack;
public:
    FxGraph mini;
private:
    bool chosen = false;
};

class FxRack final : public juce::Component
{
public:
    explicit FxRack (State&);
    void paint (juce::Graphics&) override;
    void refresh();   // 30 Hz from the editor

    void select (int effect);
    int getSelected() const noexcept { return selected; }
    void toggle (int effect);
    void dragTo (int effect, int x);   // moves an effect to the place in the chain at this x
    fx::Order order() const;
    FxGraph& graph() noexcept { return *graphs[(size_t) selected]; }

    std::vector<std::pair<int, Knob*>> macroTargets;   // modulation target -> knob, for the macro marks

private:
    struct Controls { std::vector<std::unique_ptr<Knob>> knobs; std::vector<std::unique_ptr<Pick>> picks; };
    void layout();
    void layoutPicks();
    State& state;
    juce::SharedResourcePointer<Skin> skin;
    int selected = 0;
    std::vector<std::unique_ptr<FxGraph>> graphs;
    std::vector<std::unique_ptr<EffectSlot>> slots;    // by effect
    std::vector<std::unique_ptr<EffectKey>> keys;      // by place in the chain
    std::array<Controls, fx::NumEffects> controls;
    TextButton onOff { "Off" };
    fx::Order shownOrder {};
};
} // namespace volt::ui
