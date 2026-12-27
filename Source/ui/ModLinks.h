#pragma once

#include "Controls.h"

namespace volt::ui
{
// Moving knobs with an LFO: the violet dot beside its name is dragged onto a knob. While it is dragged, every knob that can be
// moved gets a ring. Afterwards an arc shows how far the knob is moved, a white dot where it is now, and a small dial beside
// the knob sets how much.

// The dot.
class LfoGrip final : public juce::Component, public juce::SettableTooltipClient
{
public:
    LfoGrip (int lfo, juce::Point<int> centre);
    std::function<void (int lfo, juce::Point<float>)> onDrag, onDrop;   // position in the parent
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { dragging = ! e.mods.isPopupMenu(); if (dragging) onDrag (lfo, where (e)); }
    void mouseDrag (const juce::MouseEvent& e) override { if (dragging) onDrag (lfo, where (e)); }
    void mouseUp (const juce::MouseEvent& e) override { if (std::exchange (dragging, false)) onDrop (lfo, where (e)); }
    void setOn (bool b) { if (on != b) { on = b; repaint(); } }
private:
    juce::Point<float> where (const juce::MouseEvent& e) const { return e.getEventRelativeTo (getParentComponent()).position; }
    int lfo;
    bool dragging = false, on = true;
};

// How much a connection moves its knob.
class AmountDial final : public ParamControl
{
public:
    AmountDial (State&, int slot);
    std::function<void()> onShowAll;          // the page with all connections
    void place (juce::Point<float> centre, float radius);
    juce::Point<float> middle() const { return getBounds().toFloat().getCentre(); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    juce::String getTooltip() override;
    bool isDragged() const { return isMouseButtonDown(); }
    juce::String amountText() const { return valueText; }
    void setOn (bool b) { if (on != b) { on = b; repaint(); } }   // grey while its LFO is off
    void remove();
private:
    int slot;
    float radius = 8.0f;
    bool on = true;
};

// The rings, arcs and labels, over the plate and under the lists. Never takes the mouse.
class LinkLayer final : public juce::Component
{
public:
    struct Arc
    {
        juce::Point<float> centre;
        float radius = 0, low = 0, high = 0, now = -1;   // positions of the knob, 0 to 1; now below 0: nothing sounds
        bool on = true;                                  // grey while the LFO is off
        bool operator== (const Arc& o) const;
    };
    struct Ring { juce::Point<float> centre; float radius; bool under; };
    LinkLayer() { setInterceptsMouseClicks (false, false); }
    void setArcs (std::vector<Arc>);
    void setDrag (std::vector<Ring> rings, juce::Point<float> mouse, const juce::String& label);
    void endDrag() { if (dragging) { dragging = false; repaint(); } }
    bool isDragging() const noexcept { return dragging; }
    void setNote (juce::Point<float> at, const juce::String&);   // a value beside a dial; empty: none
    void paint (juce::Graphics&) override;
private:
    static juce::Rectangle<int> area (const Arc& a) { return juce::Rectangle<float> (a.centre, a.centre).expanded (a.radius + 6).getSmallestIntegerContainer(); }
    juce::Rectangle<float> pill (juce::Point<float> at, const juce::String&) const;
    std::vector<Arc> arcs;
    std::vector<Ring> rings;
    juce::Point<float> mouse, noteAt;
    juce::String label, note;
    bool dragging = false;
};

void drawArc (juce::Graphics&, juce::Point<float> centre, float radius, float from, float to, float thickness);
float movedPosition (State&, int param, int target, float amount);   // of a knob from 0 to 1, moved by a connection
} // namespace volt::ui
