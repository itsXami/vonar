#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace volt::ui
{
namespace colours
{
    // Printed on the plate, and light in the displays.
    inline const juce::Colour window { 0xff101112 }, ink { 0xffe8e8e2 }, soft { 0xff969690 };
    inline const juce::Colour text { 0xffe8ece8 }, dim { 0xff8c9492 }, faint { 0xff5c6463 }, track { 0xff2c3232 };
    // Sheets, menus and lists that open over the plate.
    inline const juce::Colour sheet { 0xff161819 }, edge { 0xff34393a }, button { 0xff262a2b }, raised { 0xff323738 }, well { 0xff0d0f10 };

    // One colour per kind of section, so it is obvious at a glance what a control belongs to.
    inline const juce::Colour osc { 0xff4ad6be };      // oscillators, unison, sub, noise, string
    inline const juce::Colour filter { 0xffff9646 };   // filter
    inline const juce::Colour env { 0xff8cd660 };      // envelopes
    inline const juce::Colour mod { 0xffaa96ff };      // LFOs
    inline const juce::Colour macro { 0xfff6c448 };    // macros
}

// Barlow Medium / SemiBold, embedded (SIL OFL). Sizes are those of a design tool: the height of the em square.
juce::Font font (float size, bool bold = false);
void text (juce::Graphics&, const juce::String&, juce::Rectangle<float>, juce::Colour, juce::Justification, float size = 13.0f, bool bold = false);
float textWidth (const juce::String&, float size = 13.0f, bool bold = false);
void chevron (juce::Graphics&, juce::Point<float> centre, juce::Colour);                    // "opens a list"
void arrow (juce::Graphics&, juce::Point<float> centre, bool right, juce::Colour);
void star (juce::Graphics&, juce::Point<float> centre, float radius, bool on, juce::Colour outline = colours::faint);   // a favourite
void drawLogo (juce::Graphics&, juce::Point<float> topLeft, float height, juce::Colour, juce::Colour pointer);

class LookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    juce::Font getPopupMenuFont() override { return font (14.0f); }
    void drawPopupMenuBackgroundWithOptions (juce::Graphics&, int w, int h, const juce::PopupMenu::Options&) override;
    int getPopupMenuBorderSize() override { return 5; }
    void getIdealPopupMenuItemSize (const juce::String&, bool separator, int standardHeight, int& w, int& h) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&, bool separator, bool active, bool highlighted, bool ticked, bool subMenu,
                            const juce::String&, const juce::String& shortcut, const juce::Drawable*, const juce::Colour*) override;
    void drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& r, const juce::String& s) override
    {
        text (g, s, r.toFloat().withTrimmedLeft (12), colours::dim, juce::Justification::centredLeft, 13.5f, true);
    }
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool over, bool down) override;
    int getDefaultScrollbarWidth() override { return 10; }
    void fillTextEditorBackground (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int, int, juce::TextEditor&) override {}
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int w, int h) override;
};
} // namespace volt::ui
