#include "ModLinks.h"

namespace volt::ui
{
using J = juce::Justification;

static float angle (float position) { return juce::MathConstants<float>::pi * (1.25f + 1.5f * position); }

void drawArc (juce::Graphics& g, juce::Point<float> c, float r, float from, float to, float thickness)
{
    juce::Path p;
    p.addCentredArc (c.x, c.y, r, r, 0.0f, angle (from), angle (to), true);
    g.strokePath (p, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

float movedPosition (State& s, int index, int target, float amount)
{
    const auto& sp = spec (index);
    float v = plainValue (s, index);
    if (target == choices::DstCutoff) v *= std::exp2 (60.0f * amount / 12.0f);   // the sound counts it in semitones
    else v += amount;
    return parameter (s, index).convertTo0to1 (juce::jlimit (sp.minValue, sp.maxValue, v));
}

// ---------------------------------------------------------------------------------------------- dot
LfoGrip::LfoGrip (int l, juce::Point<int> centre) : lfo (l)
{
    setBounds (juce::Rectangle<int> (26, 26).withCentre (centre));
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    const auto name = "LFO " + juce::String (l + 1);
    setTitle ("Connect " + name);
    setTooltip ("Drag this dot onto a knob, and " + name + " moves the knob. For the effects, hold it over the Effects key first");
}

void LfoGrip::paint (juce::Graphics& g)
{
    const auto c = getLocalBounds().toFloat().getCentre();
    const bool hot = isMouseOverOrDragging();
    const auto colour = on ? colours::mod : colours::faint;
    g.setColour (colour.withAlpha (hot ? 0.4f : 0.2f));
    g.fillEllipse (juce::Rectangle<float> (15, 15).withCentre (c).expanded (hot ? 2.0f : 0.0f));
    g.setColour (colour);
    g.fillEllipse (juce::Rectangle<float> (8.4f, 8.4f).withCentre (c));
}

// ---------------------------------------------------------------------------------------------- dial
AmountDial::AmountDial (State& s, int n) : ParamControl (s, Mod1_Src + n * kModSlotParamCount + 2), slot (n) { refresh(); }

void AmountDial::place (juce::Point<float> c, float r)
{
    radius = r;
    setBounds (juce::Rectangle<float> (c, c).expanded (r + 4).getSmallestIntegerContainer());
}

juce::String AmountDial::getTooltip()
{
    const int b = Mod1_Src + slot * kModSlotParamCount;
    return displayText (state, b) + " to " + displayText (state, b + 1) + ": " + valueText + ". Drag to set how much, right-click to remove";
}

void AmountDial::remove()
{
    const int b = Mod1_Src + slot * kModSlotParamCount;
    setOnce (state, b, 0.0f);
    setOnce (state, b + 1, 0.0f);
    setOnce (state, b + 2, 0.0f);
}

void AmountDial::mouseDown (const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu()) { ParamControl::mouseDown (e); return; }
    const int b = Mod1_Src + slot * kModSlotParamCount;
    juce::PopupMenu m;
    m.addSectionHeader (displayText (state, b) + " to " + displayText (state, b + 1));
    m.addItem ("Remove", [this] { remove(); });
    m.addItem ("The other way round", [this] { setOnce (state, index, -plainValue (state, index)); });
    m.addItem ("Show all connections", [this] { if (onShowAll) onShowAll(); });
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withDeletionCheck (*this));
}

void AmountDial::paint (juce::Graphics& g)
{
    const auto c = getLocalBounds().toFloat().getCentre();
    g.setColour (juce::Colour (0xff0c0d0e));
    g.fillEllipse (juce::Rectangle<float> (c, c).expanded (radius + 2.2f));
    const auto tint = [this] (juce::uint32 argb) { const juce::Colour full (argb); return on ? full : full.withSaturation (0.0f); };
    g.setColour (tint (isMouseOverOrDragging() ? 0xff4a4270 : 0xff262238));
    g.fillEllipse (juce::Rectangle<float> (c, c).expanded (radius));
    const float w = radius * 0.34f, r = radius - w * 0.5f;
    g.setColour (tint (0xff4a426e));
    drawArc (g, c, r, 0, 1, w);
    g.setColour (on ? colours::mod : colours::dim);
    drawArc (g, c, r, std::min (0.5f, norm), std::max (0.5f, norm), w);
}

// ---------------------------------------------------------------------------------------------- layer
bool LinkLayer::Arc::operator== (const Arc& o) const
{
    const auto same = [] (float a, float b) { return std::abs (a - b) < 0.002f; };
    return on == o.on && centre == o.centre && same (radius, o.radius) && same (low, o.low) && same (high, o.high) && same (now, o.now);
}

void LinkLayer::setArcs (std::vector<Arc> next)
{
    for (size_t i = 0; i < std::max (next.size(), arcs.size()); ++i)
    {
        const bool a = i < arcs.size(), b = i < next.size();
        if (a && b && arcs[i] == next[i]) continue;
        if (a) repaint (area (arcs[i]));
        if (b) repaint (area (next[i]));
    }
    arcs = std::move (next);
}

void LinkLayer::setDrag (std::vector<Ring> r, juce::Point<float> m, const juce::String& s)
{
    dragging = true;
    rings = std::move (r);
    mouse = m;
    label = s;
    repaint();
}

juce::Rectangle<float> LinkLayer::pill (juce::Point<float> at, const juce::String& s) const
{
    const float w = textWidth (s, 14) + 22;
    return { std::min (at.x, (float) getWidth() - w - 8), juce::jlimit (8.0f, (float) getHeight() - 36, at.y), w, 28 };
}

void LinkLayer::setNote (juce::Point<float> at, const juce::String& s)
{
    if (at == noteAt && s == note) return;
    if (note.isNotEmpty()) repaint (pill (noteAt, note).expanded (2).getSmallestIntegerContainer());
    noteAt = at;
    note = s;
    if (note.isNotEmpty()) repaint (pill (noteAt, note).expanded (2).getSmallestIntegerContainer());
}

void LinkLayer::paint (juce::Graphics& g)
{
    const auto drawPill = [&] (juce::Point<float> at, const juce::String& s) {
        const auto r = pill (at, s);
        g.setColour (colours::sheet);
        g.fillRoundedRectangle (r, 4);
        g.setColour (colours::edge);
        g.drawRoundedRectangle (r.reduced (0.5f), 4, 1);
        text (g, s, r, colours::text, J::centred, 14);
    };
    if (! dragging)
    {
        for (const auto& a : arcs)
        {
            g.setColour (a.on ? colours::mod : colours::faint);
            drawArc (g, a.centre, a.radius, a.low, std::max (a.high, a.low + 0.002f), a.radius > 30 ? 3.4f : 2.6f);
            if (a.now >= 0)
            {
                const float t = angle (a.now), d = a.radius > 30 ? 8.0f : 6.0f;
                g.setColour (colours::text);
                g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (a.centre.translated (a.radius * std::sin (t), -a.radius * std::cos (t))));
            }
        }
        if (note.isNotEmpty()) drawPill (noteAt, note);
        return;
    }
    for (const auto& r : rings)
    {
        g.setColour (colours::mod.withAlpha (r.under ? 1.0f : 0.5f));
        drawArc (g, r.centre, r.radius + (r.under ? 2.0f : 0.0f), 0, 1, r.under ? 3.4f : 1.6f);
    }
    g.setColour (colours::mod.withAlpha (0.25f));
    g.fillEllipse (juce::Rectangle<float> (30, 30).withCentre (mouse));
    g.setColour (colours::mod);
    g.fillEllipse (juce::Rectangle<float> (17, 17).withCentre (mouse));
    if (label.isNotEmpty()) drawPill (mouse.translated (18, 2), label);
}
} // namespace volt::ui
