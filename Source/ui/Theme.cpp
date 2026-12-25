#include "Theme.h"
#include "VoltFontData.h"

namespace volt::ui
{
namespace
{
// Released together with JUCE's message manager objects, never after them.
struct Faces final : juce::DeletedAtShutdown
{
    ~Faces() override { clearSingletonInstance(); }
    juce::Typeface::Ptr medium = juce::Typeface::createSystemTypefaceFor (VoltFontData::BarlowMedium_ttf, VoltFontData::BarlowMedium_ttfSize);
    juce::Typeface::Ptr semi = juce::Typeface::createSystemTypefaceFor (VoltFontData::BarlowSemiBold_ttf, VoltFontData::BarlowSemiBold_ttfSize);
    JUCE_DECLARE_SINGLETON_INLINE (Faces, false)
};
} // namespace

juce::Font font (float size, bool bold)
{
    return juce::Font (juce::FontOptions (bold ? Faces::getInstance()->semi : Faces::getInstance()->medium).withPointHeight (size));
}

void text (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, juce::Colour c, juce::Justification j, float size, bool bold)
{
    g.setColour (c);
    g.setFont (font (size, bold));
    g.drawText (s, r, j, true);
}

float textWidth (const juce::String& s, float size, bool bold) { return juce::GlyphArrangement::getStringWidth (font (size, bold), s); }

void chevron (juce::Graphics& g, juce::Point<float> c, juce::Colour col)
{
    juce::Path p;
    p.startNewSubPath (c.translated (-4, -2)); p.lineTo (c.translated (0, 2)); p.lineTo (c.translated (4, -2));
    g.setColour (col);
    g.strokePath (p, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void arrow (juce::Graphics& g, juce::Point<float> c, bool right, juce::Colour col)
{
    const float d = right ? 4.0f : -4.0f;
    juce::Path p;
    p.startNewSubPath (c.translated (-d, -8)); p.lineTo (c.translated (d, 0)); p.lineTo (c.translated (-d, 8));
    g.setColour (col);
    g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// The word mark drawn from strokes; the O is a knob with an amber pointer.
void star (juce::Graphics& g, juce::Point<float> c, float r, bool on, juce::Colour outline)
{
    juce::Path p;
    p.addStar (c, 5, r * 0.46f, r);
    g.setColour (on ? colours::macro : outline);
    if (on) g.fillPath (p); else g.strokePath (p, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved));
}

void drawLogo (juce::Graphics& g, juce::Point<float> at, float height, juce::Colour c, juce::Colour pointer)
{
    const juce::Graphics::ScopedSaveState state (g);
    g.addTransform (juce::AffineTransform::scale (height / 18.0f).translated (at));
    constexpr float h = 18.0f, w = 3.4f, half = w * 0.5f;
    juce::Path m;
    m.startNewSubPath (0, 0); m.lineTo (7.5f, h - 1); m.lineTo (15, 0);                                    // V
    const float cx = 30.0f, cy = h * 0.5f, r = h * 0.5f - half + 0.6f;
    m.addCentredArc (cx, cy, r, r, 0, -2.41f, 2.41f, true);                                                // O, open at the bottom
    m.startNewSubPath (46, h); m.lineTo (46, half); m.lineTo (57, h - half); m.lineTo (57, 0);             // N
    m.startNewSubPath (63, h); m.lineTo (70.5f, half); m.lineTo (78, h);                                   // A
    m.startNewSubPath (66.4f, h * 0.68f); m.lineTo (74.6f, h * 0.68f);
    m.startNewSubPath (85.7f, h); m.lineTo (85.7f, half); m.lineTo (91.7f, half);                          // R
    m.addCentredArc (91.7f, half + 4.15f, 4.15f, 4.15f, 0, 0, juce::MathConstants<float>::pi);
    m.lineTo (85.7f, 10);
    m.startNewSubPath (90.2f, 10); m.lineTo (96.7f, h);
    g.setColour (c);
    g.strokePath (m, juce::PathStrokeType (w, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
    g.setColour (pointer);
    g.drawLine (cx, cy, cx + (r - 1.0f) * std::sin (0.733f), cy - (r - 1.0f) * std::cos (0.733f), 2.6f);
}

LookAndFeel::LookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, colours::sheet);
    setColour (juce::PopupMenu::textColourId, colours::text);
    setColour (juce::TextEditor::textColourId, colours::text);
    setColour (juce::TextEditor::backgroundColourId, colours::well);
    setColour (juce::TextEditor::highlightColourId, juce::Colour (0xff6a5420));
    setColour (juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    setColour (juce::CaretComponent::caretColourId, colours::text);
}

void LookAndFeel::fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor& e)
{
    g.setColour (e.findColour (juce::TextEditor::backgroundColourId));
    g.fillRoundedRectangle (0, 0, (float) w, (float) h, 3.0f);
}

void LookAndFeel::drawPopupMenuBackgroundWithOptions (juce::Graphics& g, int w, int h, const juce::PopupMenu::Options&)
{
    g.fillAll (colours::sheet);
    g.setColour (colours::edge);
    g.drawRect (0, 0, w, h);
}

void LookAndFeel::getIdealPopupMenuItemSize (const juce::String& s, bool separator, int, int& w, int& h)
{
    h = separator ? 9 : 26;
    w = separator ? 50 : juce::roundToInt (textWidth (s, 14)) + 56;
}

void LookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool separator, bool active, bool highlighted, bool ticked,
                                     bool subMenu, const juce::String& s, const juce::String&, const juce::Drawable*, const juce::Colour* c)
{
    const auto r = area.toFloat();
    if (separator)
    {
        g.setColour (colours::edge);
        g.fillRect (r.reduced (8, 0).withHeight (1).withCentre (r.getCentre()));
        return;
    }
    if (highlighted && active)
    {
        g.setColour (colours::raised);
        g.fillRoundedRectangle (r.reduced (4, 1), 3);
    }
    const auto col = c != nullptr ? *c : active ? colours::text : colours::faint;
    text (g, s, r.withTrimmedLeft (28).withTrimmedRight (20), col, juce::Justification::centredLeft, 14);
    if (ticked)
    {
        juce::Path p;
        const float x = r.getX() + 12, y = r.getCentreY();
        p.startNewSubPath (x, y); p.lineTo (x + 3, y + 3.5f); p.lineTo (x + 8.5f, y - 4);
        g.setColour (col);
        g.strokePath (p, juce::PathStrokeType (1.7f));
    }
    if (subMenu)
    {
        juce::Path p;
        const juce::Point<float> m (r.getRight() - 14, r.getCentreY());
        p.startNewSubPath (m.translated (-2, -4)); p.lineTo (m.translated (2, 0)); p.lineTo (m.translated (-2, 4));
        g.setColour (colours::dim);
        g.strokePath (p, juce::PathStrokeType (1.5f));
    }
}

void LookAndFeel::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int, int w, int h, bool vertical, int start, int size, bool over, bool down)
{
    if (! vertical || size >= h) return;
    g.setColour (juce::Colour (over || down ? 0xff6c7473u : 0xff434a4bu));
    g.fillRoundedRectangle ((float) x + 3, (float) start + 1, (float) w - 5, (float) size - 2, 2.5f);
}

juce::Rectangle<int> LookAndFeel::getTooltipBounds (const juce::String& s, juce::Point<int> pos, juce::Rectangle<int> parent)
{
    const int w = juce::roundToInt (textWidth (s, 13)) + 20, h = 26;
    return juce::Rectangle<int> (pos.x > parent.getCentreX() ? pos.x - w - 12 : pos.x + 18, pos.y > parent.getCentreY() ? pos.y - h - 6 : pos.y + 16, w, h)
        .constrainedWithin (parent);
}

void LookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& s, int w, int h)
{
    g.fillAll (colours::ink);
    text (g, s, { 0, 0, (float) w, (float) h }, juce::Colour (0xff0c0d0e), juce::Justification::centred, 13);
}
} // namespace volt::ui
