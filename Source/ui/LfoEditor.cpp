#include "LfoEditor.h"

namespace volt::ui
{
using J = juce::Justification;
static const char* const kGridProp = "lfoGrid";

void drawCurve (juce::Graphics& g, const LfoCurve& c, juce::Rectangle<float> r, juce::Colour colour, float thickness, float fill)
{
    juce::Path line;
    const auto at = [&] (float x, float y) { return juce::Point<float> (r.getX() + x * r.getWidth(), r.getBottom() - y * r.getHeight()); };
    line.startNewSubPath (at (0, c.points.front().y));
    for (size_t i = 0; i + 1 < c.points.size(); ++i)
    {
        const auto& a = c.points[i];
        const auto& b = c.points[i + 1];
        const int n = std::abs (a.bend) < 0.01f || b.x - a.x < 1.0e-4f ? 1 : juce::jlimit (6, 60, juce::roundToInt ((b.x - a.x) * r.getWidth() / 3.0f));
        for (int k = 1; k <= n; ++k)
        {
            const float u = (float) k / (float) n;
            line.lineTo (at (a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * LfoCurve::bent (u, a.bend)));
        }
    }
    juce::Path body (line);
    body.lineTo (r.getBottomRight());
    body.lineTo (r.getBottomLeft());
    body.closeSubPath();
    g.setColour (colour.withMultipliedAlpha (fill));
    g.fillPath (body);
    g.setColour (colour);
    g.strokePath (line, juce::PathStrokeType (thickness, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
}

// ---------------------------------------------------------------------------------------------- graph
bool LfoEditor::Graph::canBend (int i) const
{
    const auto& a = owner.curve.points[(size_t) i];
    const auto& b = owner.curve.points[(size_t) i + 1];
    return (b.x - a.x) * inner().getWidth() > 18.0f && std::abs (b.y - a.y) > 0.01f;
}

juce::Point<float> LfoEditor::Graph::middle (int i) const
{
    const auto& a = owner.curve.points[(size_t) i];
    const auto& b = owner.curve.points[(size_t) i + 1];
    return at ((a.x + b.x) * 0.5f, a.y + (b.y - a.y) * LfoCurve::bent (0.5f, a.bend));
}

void LfoEditor::Graph::find (juce::Point<float> p)
{
    const auto& all = owner.curve.points;
    point = bend = -1;
    float best = 11.0f;
    for (int i = 0; i < (int) all.size(); ++i)
        if (const float d = p.getDistanceFrom (at (all[(size_t) i].x, all[(size_t) i].y)); d < best) { best = d; point = i; }
    if (point >= 0) return;
    best = 10.0f;
    for (int i = 0; i + 1 < (int) all.size(); ++i)
        if (const float d = p.getDistanceFrom (middle (i)); canBend (i) && d < best) { best = d; bend = i; }
}

float LfoEditor::Graph::snapped (float x, bool free) const
{
    if (free || owner.grid <= 0) return x;
    const float near = std::round (x * (float) owner.grid) / (float) owner.grid;
    return near;
}

void LfoEditor::Graph::mouseMove (const juce::MouseEvent& e)
{
    const int p = point, b = bend;
    find (e.position);
    setMouseCursor (point >= 0 ? juce::MouseCursor::DraggingHandCursor : bend >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::CrosshairCursor);
    if (p != point || b != bend) repaint();
}

void LfoEditor::Graph::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() || (justAdded && e.getNumberOfClicks() > 1)) return;   // a double click adds one point, not two
    find (e.position);
    before = owner.curve.toString();
    dragging = true;
    if (point < 0 && bend < 0)
    {
        const auto r = inner();
        point = owner.curve.add (snapped (juce::jlimit (0.0f, 1.0f, (e.position.x - r.getX()) / r.getWidth()), e.mods.isShiftDown()), (r.getBottom() - e.position.y) / r.getHeight());
        justAdded = point >= 0;
        if (justAdded) owner.store();
    }
    else if (e.getNumberOfClicks() < 2) justAdded = false;
    repaint();
}

void LfoEditor::Graph::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging || (point < 0 && bend < 0) || e.getDistanceFromDragStart() < 3) return;
    const auto r = inner();
    float y = (r.getBottom() - e.position.y) / r.getHeight();
    if (point >= 0)
    {
        // The top, the middle and the bottom hold on to a point a little.
        for (float line : { 0.0f, 0.5f, 1.0f }) if (! e.mods.isShiftDown() && std::abs (y - line) * r.getHeight() < 5.0f) y = line;
        owner.curve.move (point, snapped ((e.position.x - r.getX()) / r.getWidth(), e.mods.isShiftDown()), y);
    }
    else
    {
        auto& a = owner.curve.points[(size_t) bend];
        const float to = owner.curve.points[(size_t) bend + 1].y;
        a.bend = LfoCurve::bendThrough ((y - a.y) / (to - a.y));
    }
    owner.store();
    repaint();
}

void LfoEditor::Graph::mouseUp (const juce::MouseEvent& e)
{
    if (! dragging) return;
    dragging = false;
    owner.keep (before);
    find (e.position);
    repaint();
}

void LfoEditor::Graph::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() || justAdded) { justAdded = false; return; }   // the first click has just made this point
    const auto was = owner.curve.toString();
    if (point >= 0 && owner.curve.remove (point)) point = -1;
    else if (bend >= 0) owner.curve.points[(size_t) bend].bend = 0.0f;
    else return;
    dragging = false;
    owner.store();
    owner.keep (was);
    repaint();
}

void LfoEditor::Graph::paint (juce::Graphics& g)
{
    const auto all = getLocalBounds().toFloat();
    const auto r = inner();
    g.setColour (colours::well);
    g.fillRoundedRectangle (all, 3);
    const int columns = owner.grid > 0 ? owner.grid : 4, strong = columns % 3 == 0 && columns % 4 == 0 ? 3 : std::max (1, columns / 4);
    for (int i = 1; i < columns; ++i)
    {
        g.setColour (i % strong == 0 ? colours::edge : juce::Colour (0xff1e2223));
        g.fillRect (r.getX() + r.getWidth() * (float) i / (float) columns - 0.5f, all.getY(), 1.0f, all.getHeight());
    }
    for (int i = 1; i < 4; ++i)
    {
        g.setColour (i == 2 ? colours::edge : juce::Colour (0xff1e2223));
        g.fillRect (all.getX(), r.getY() + r.getHeight() * (float) i / 4.0f - 0.5f, all.getWidth(), 1.0f);
    }
    const auto colour = owner.isDrawn() && owner.shownOn ? colours::mod : colours::dim;
    drawCurve (g, owner.curve, r, colour, 2.6f, 0.16f);
    const auto& points = owner.curve.points;
    for (int i = 0; i + 1 < (int) points.size(); ++i)
        if (canBend (i))
        {
            const float d = i == bend ? 11.0f : 6.0f;
            g.setColour (i == bend ? colours::text : colour);
            g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (middle (i)));
        }
    for (int i = 0; i < (int) points.size(); ++i)
    {
        const auto c = at (points[(size_t) i].x, points[(size_t) i].y);
        if (i == point) { g.setColour (colours::text); g.fillEllipse (juce::Rectangle<float> (15, 15).withCentre (c)); continue; }
        g.setColour (colours::well);
        g.fillEllipse (juce::Rectangle<float> (11, 11).withCentre (c));
        g.setColour (colour);
        g.drawEllipse (juce::Rectangle<float> (9, 9).withCentre (c), 2.2f);
    }
    if (play >= 0.0f)
    {
        g.setColour (colours::text.withAlpha (0.6f));
        g.fillRect (r.getX() + r.getWidth() * play - 0.7f, all.getY(), 1.4f, all.getHeight());
    }
}

void LfoEditor::Tile::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (isMouseOver() ? colours::raised : colours::button);
    g.fillRoundedRectangle (r, 3);
    drawCurve (g, curve, { 10, 9, r.getWidth() - 20, 34 }, colours::mod, 1.6f, 0.1f);
    text (g, name, r.withTop (r.getBottom() - 23), colours::text, J::centred, 13);
}

// ---------------------------------------------------------------------------------------------- sheet
LfoEditor::LfoEditor (State& s, std::array<CurveHistory, 2>& h, int l)
    : state (s), history (h), rate (s, Lfo1_Rate), depth (s, Lfo1_Depth)
{
    setBounds (36, 76, 1168, 516);
    grid = (int) state.state.getProperty (kGridProp, 16);
    const auto put = [this] (TextButton& b, int x, int y, int w, int height, std::function<void()> f) { b.setBounds (x, y, w, height); b.onPress = std::move (f); addAndMakeVisible (b); };
    put (one, 16, 16, 72, 30, [this] { setLfo (0); });
    put (two, 94, 16, 72, 30, [this] { setLfo (1); });
    put (onOff, 176, 16, 48, 30, [this] { toggle (Lfo1_On + lfo); });
    onOff.setTooltip ("Switch this LFO on or off. Its shape and connections stay");
    put (undo, 848, 16, 58, 30, [this] { step (history[(size_t) lfo].undo, history[(size_t) lfo].redo); });
    put (redo, 912, 16, 58, 30, [this] { step (history[(size_t) lfo].redo, history[(size_t) lfo].undo); });
    put (clear, 976, 16, 58, 30, [this] { const auto was = curve.toString(); curve.points = { { 0, 0.5f, 0 }, { 1, 0.5f, 0 } }; store(); keep (was); });
    put (close, 1076, 16, 76, 30, [this] { if (onClose) onClose(); });
    clear.setTooltip ("A flat line in the middle: the LFO moves nothing");
    graph.setBounds (16, 60, 1136, 300);
    addAndMakeVisible (graph);
    int x = 16;
    for (const auto& shape : LfoCurve::shapes())
    {
        tiles.push_back (std::make_unique<Tile> (shape, [this, &shape] { const auto was = curve.toString(); curve.points = shape.points; store(); keep (was); }));
        tiles.back()->setBounds (x, 424, 88, 72);
        tiles.back()->setTooltip (juce::String ("Start from ") + shape.name);
        addAndMakeVisible (*tiles.back());
        x += 96;
    }
    put (gridKey, 624, 424, 94, 32, [this] { showGrids(); });
    gridKey.setWell();
    gridKey.setTooltip ("Points stop at these lines. Hold Shift to place them anywhere");
    rate.setBounds (728, 424, 94, 32);
    depth.setBounds (832, 424, 94, 32);
    addAndMakeVisible (rate);
    addAndMakeVisible (depth);
    put (sync, 944, 424, 56, 32, [this] { toggle (first() + 1); });
    put (retrigger, 1006, 424, 82, 32, [this] { toggle (first() + 5); if (plainValue (state, first() + 5) < 0.5f) setOnce (state, Lfo1_Once + lfo, 0.0f); });
    put (once, 1094, 424, 58, 32, [this] { toggle (Lfo1_Once + lfo); if (plainValue (state, Lfo1_Once + lfo) >= 0.5f) setOnce (state, first() + 5, 1.0f); });
    sync.setTooltip ("The rate is a note length and follows the tempo of the song");
    retrigger.setTooltip ("The shape starts again with every note");
    once.setTooltip ("The shape plays once per note and stays at its end");
    setLfo (l);
}

void LfoEditor::setLfo (int l)
{
    lfo = juce::jlimit (0, 1, l);
    one.setOn (lfo == 0);
    two.setOn (lfo == 1);
    depth.bind (first() + 4, {});
    graph.point = graph.bend = -1;
    curve = PresetManager::getLfoCurve (state, lfo);
    refresh();
    repaint();
}

void LfoEditor::store()
{
    PresetManager::setLfoCurve (state, lfo, curve);
    history[(size_t) lfo].now = curve.toString();
    if (! isDrawn()) setOnce (state, Lfo1_Drawn + lfo, 1.0f);
}

void LfoEditor::keep (const juce::String& before)
{
    if (before == curve.toString()) return;
    auto& h = history[(size_t) lfo];
    h.undo.push_back (before);
    if (h.undo.size() > 100) h.undo.erase (h.undo.begin());
    h.redo.clear();
    state.processor.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
    refresh();
    repaint();
}

void LfoEditor::step (std::vector<juce::String>& from, std::vector<juce::String>& to)
{
    if (from.empty()) return;
    to.push_back (curve.toString());
    LfoCurve::fromString (from.back(), curve);
    from.pop_back();
    graph.point = graph.bend = -1;
    store();
    refresh();
    repaint();
}

void LfoEditor::toggle (int p) { setOnce (state, p, plainValue (state, p) >= 0.5f ? 0.0f : 1.0f); refresh(); }

void LfoEditor::showGrids()
{
    juce::PopupMenu m;
    for (int n : { 0, 4, 8, 12, 16, 24, 32 })
        m.addItem (n == 0 ? juce::String ("Off") : "1/" + juce::String (n) + (n % 3 == 0 ? "  (triplets)" : ""), true, n == grid,
                   [this, n] { grid = n; state.state.setProperty (kGridProp, n, nullptr); refresh(); repaint(); });
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (gridKey).withDeletionCheck (*this));
}

void LfoEditor::refresh()
{
    auto& h = history[(size_t) lfo];
    const auto saved = PresetManager::getLfoCurve (state, lfo).toString();
    if (saved != h.now)   // another preset or project
    {
        h = {};
        h.now = saved;
        LfoCurve::fromString (saved, curve);
        graph.point = graph.bend = -1;
        repaint();
    }
    undo.setEnabled (! h.undo.empty());
    redo.setEnabled (! h.redo.empty());
    gridKey.setLabel (grid == 0 ? juce::String ("Off") : "1/" + juce::String (grid));
    rate.bind (plainValue (state, first() + 1) >= 0.5f ? first() + 3 : first() + 2, {});
    rate.refresh();
    depth.refresh();
    sync.setOn (plainValue (state, first() + 1) >= 0.5f);
    once.setOn (plainValue (state, Lfo1_Once + lfo) >= 0.5f);
    retrigger.setOn (plainValue (state, first() + 5) >= 0.5f || plainValue (state, Lfo1_Once + lfo) >= 0.5f);
    const bool on = plainValue (state, Lfo1_On + lfo) >= 0.5f;
    onOff.setLabel (on ? "On" : "Off");
    onOff.setOn (on);
    if (isDrawn() != shownDrawn || on != shownOn) { shownDrawn = isDrawn(); shownOn = on; repaint(); }
    const float now = phase && isDrawn() ? phase (lfo) : -1.0f;
    if (! juce::approximatelyEqual (now, graph.play)) { graph.play = now; graph.repaint(); }
}

void LfoEditor::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (colours::sheet);
    g.fillRoundedRectangle (r, 5);
    g.setColour (colours::edge);
    g.drawRoundedRectangle (r.reduced (0.5f), 5, 1);
    const auto title = "LFO " + juce::String (lfo + 1);
    if (! shownOn || ! shownDrawn)
        text (g, ! shownOn ? title + " is off and moves nothing." : title + " plays " + displayText (state, first()) + " now. Draw here or choose a shape to use the drawing instead.",
              { 238, 16, 600, 30 }, colours::soft, J::centredLeft, 14);
    text (g, "Click to add a point, drag to move it, double-click to remove it. The small dots bend the line.", { 16, 368, 900, 20 }, colours::dim, J::centredLeft, 14);
    const std::pair<int, const char*> names[] = { { 16, "Shapes" }, { 624, "Grid" }, { 728, "Rate" }, { 832, "Depth" } };
    for (const auto& [x, name] : names) text (g, name, { (float) x, 398, 90, 20 }, colours::dim, J::centredLeft, 14);
}
} // namespace volt::ui
