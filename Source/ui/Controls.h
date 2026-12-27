#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Skin.h"
#include "Theme.h"
#include "../Params.h"

namespace volt::ui
{
using State = juce::AudioProcessorValueTreeState;
juce::RangedAudioParameter& parameter (State&, int index);
float plainValue (State&, int index);
void setOnce (State&, int index, float plain);              // one complete change, as the host expects it

// How the window writes a value ("16 L", "+3.0 dB", "Low-pass 24") and what can be typed for it.
juce::String displayText (State&, int index);
juce::StringArray displayChoices (int index);
bool parseDisplayText (int index, const juce::String&, float& plain);

// Base of everything that edits one parameter. The interface polls: refresh() is called 30 times a second and repaints only
// what changed, so host automation, presets and other windows all show up the same way.
class ParamControl : public juce::Component, public juce::SettableTooltipClient
{
public:
    ParamControl (State&, int paramIndex, const juce::String& caption = {});
    ~ParamControl() override;
    void bind (int paramIndex, const juce::String& caption);
    int getIndex() const noexcept { return index; }
    virtual void refresh();
    void setActive (bool);                    // false: shown dimmed, because it has no effect on the sound right now
    bool isActive() const noexcept { return active; }
    juce::String getTooltip() override;

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    std::function<void()> onTouch;            // before a change made with the mouse

protected:
    enum class Drag { Vertical, Horizontal, None };
    juce::RangedAudioParameter& param() const { return parameter (state, index); }
    void setNorm (float);
    void showMenu();
    void typeValue();
    void closeEditor();
    virtual juce::Rectangle<int> valueArea() const { return getLocalBounds(); }

    State& state;
    int index = 0;
    juce::String caption, valueText;
    float norm = -1.0f;
    bool active = true;
    Drag drag = Drag::Vertical;
    float dragPixels = 170.0f;

private:
    float dragNorm = 0.0f;
    juce::Point<float> last;
    bool dragging = false;
    std::unique_ptr<juce::TextEditor> editor;
};

// The menu of a choice parameter, opened below `area` of `owner`.
void showChoices (juce::Component& owner, juce::Rectangle<int> area, State&, int index);

// A knob: the plate has it without a pointer, because it looks the same at every angle; name and value are printed below it.
// The effects page draws the knobs themselves too, because their number changes.
class Knob final : public ParamControl
{
public:
    Knob (State&, int param, const juce::String& caption, juce::Point<int> centre, int diameter, int width);
    void place (juce::Point<int> centre);
    juce::Point<int> middle() const { return getPosition() + centre; }
    int getDiameter() const noexcept { return diameter; }
    float ringRadius() const { return (float) diameter * 0.565f + (diameter < 60 ? 2.0f : 1.0f); }   // just outside the knob
    void setMode (int choiceParam) { mode = choiceParam; refresh(); }   // the name is that of a choice, which opens its list (Warp)
    void setMacroMark (bool);                 // a dot: a macro moves this knob
    void setOff (bool);                       // it belongs to something that is switched off: grey, and nothing to turn
    void setCap (float radius) { cap = radius; }   // of its coloured top, which turns grey while the knob is not active
    void refresh() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

    // Macros: their names can be changed, and they show what they move.
    std::function<void (const juce::String&)> onRename;
    void setCaption (const juce::String& s) { if (caption != s) { caption = s; repaint(); } }
    void setTarget (const juce::String& shown, const juce::String& all);

private:
    juce::Rectangle<int> valueArea() const override;
    juce::Rectangle<int> nameArea() const;
    int diameter, width, mode = -1, modeValue = -1;
    float cap = 0.0f;
    bool mark = false, off = false;
    juce::Point<int> centre;
    juce::String target;
    std::unique_ptr<juce::TextEditor> nameEditor;
};

void drawPointer (juce::Graphics&, juce::Point<float> centre, float diameter, float norm, float alpha);

// A fader of an envelope with its name and value below the slot.
class Fader final : public ParamControl
{
public:
    Fader (State&, juce::Rectangle<int> slot);
    void setParam (int index, const juce::String& caption);   // -1: the slot stays empty
    void refresh() override { if (used) ParamControl::refresh(); }
    void paint (juce::Graphics&) override;
private:
    juce::Rectangle<int> valueArea() const override { return getLocalBounds().removeFromBottom (36); }
    juce::SharedResourcePointer<Skin> skin;
    bool used = true;
    int slotHeight;
    static constexpr int kTop = 14;
};

// The value of a choice, or of a switch, as text in a display. A choice opens its list, a switch is turned over.
class Pick final : public ParamControl
{
public:
    Pick (State&, int param, juce::Colour, float size, bool bold = false);
    void setWords (const juce::String& off, const juce::String& on) { words = { off, on }; refresh(); }
    void setColour (juce::Colour c) { if (c != colour) { colour = c; repaint(); } }
    void setSwitches (const std::vector<std::pair<int, juce::String>>& s) { switches = s; }   // more lines in the same list
    void setDrawing (int param, std::function<void()> edit) { drawn = param; onEdit = std::move (edit); refresh(); }   // LFO shapes: one more, drawn by hand
    std::function<void (int width)> onWidth;   // the text got another width
    void refresh() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override {}
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    juce::String getTooltip() override { return parameter (state, index).getName (60); }
    int idealWidth() const;
private:
    juce::Colour colour;
    float size;
    bool bold;
    juce::StringArray words;
    std::vector<std::pair<int, juce::String>> switches;
    int drawn = -1;
    std::function<void()> onEdit;
};

// How much one connection moves its target: a line from the middle.
class AmountSlider final : public ParamControl
{
public:
    AmountSlider (State&, int param);
    void setColour (juce::Colour c) { if (c != colour) { colour = c; repaint(); } }
    void paint (juce::Graphics&) override;
    void resized() override { dragPixels = (float) lineWidth(); }
private:
    static constexpr int kValue = 62;
    int lineWidth() const { return getWidth() - kValue; }
    juce::Rectangle<int> valueArea() const override { return getLocalBounds().removeFromRight (kValue - 8); }
    juce::Colour colour;
};

// A value in a dark field of a sheet: a choice opens its list, anything else is dragged up and down.
class ValueField final : public ParamControl
{
public:
    ValueField (State& s, int param) : ParamControl (s, param) { refresh(); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (! isList() && ! e.mods.isPopupMenu()) typeValue(); }
private:
    bool isList() const { return spec (index).type == ParamType::Choice; }
};

// A key of the plate with its printed name and, for most of them, a lamp. Reacts to the press, not the release: some hosts
// take the mouse away in between, and the click would be lost.
class Key : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum Glyph { Word, Previous, Next };
    Key (const juce::String& name, juce::Rectangle<int> place, Glyph = Word);
    std::function<void()> onPress;
    void setLit (bool);
    bool isLit() const noexcept { return lit; }
    void setLabel (const juce::String& s) { if (s != label) { label = s; setTitle (s); repaint(); } }
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { down = false; repaint(); }
protected:
    juce::SharedResourcePointer<Skin> skin;
    juce::String label;
    Glyph glyph;
    float fontSize = 14.5f;
    bool lit = false, down = false;
};

// A key that switches a parameter.
class SwitchKey final : public Key
{
public:
    SwitchKey (State&, int param, const juce::String& name, juce::Rectangle<int> place);
    void refresh();
private:
    State& state;
    int index;
};

// Text that is a button: on sheets with a background, on the plate or in lists without.
class TextButton final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit TextButton (const juce::String& s, bool filled = true) : label (s), fill (filled) { setMouseCursor (juce::MouseCursor::PointingHandCursor); setTitle (s); }
    std::function<void()> onPress;
    void setOn (bool b) { if (on != b) { on = b; repaint(); } }
    void setLabel (const juce::String& s) { if (label != s) { label = s; repaint(); } }
    void setMenu (juce::Colour c, float fontSize) { menu = true; colour = c; size = fontSize; }
    void setWell() { well = true; }           // a list in a dark field of a sheet
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu() && isEnabled() && onPress) onPress(); }
    void enablementChanged() override { repaint(); }
private:
    juce::String label;
    bool fill, on = false, menu = false, well = false;
    juce::Colour colour = colours::text;
    float size = 14.0f;
};
} // namespace volt::ui
