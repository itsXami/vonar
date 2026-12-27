#include "Controls.h"

namespace volt::ui
{
using J = juce::Justification;

// ---------------------------------------------------------------------------------------------- values as text
juce::RangedAudioParameter& parameter (State& s, int i) { return *s.getParameter (spec (i).id); }
float plainValue (State& s, int i) { return s.getRawParameterValue (spec (i).id)->load(); }

void setOnce (State& s, int i, float plain)
{
    auto& p = parameter (s, i);
    p.beginChangeGesture();
    p.setValueNotifyingHost (p.convertTo0to1 (plain));
    p.endChangeGesture();
}

juce::StringArray displayChoices (int i)
{
    switch (i)
    {
        case FltType: return { "Low-pass 12", "Low-pass 24", "High-pass", "Band-pass", "Notch", "Ladder", "Formant", "Comb +", juce::String ("Comb ") + juce::String::charToString (0x2212) };
        case ArpMode: return { "Up", "Down", "Up-down", "Random" };
        case DlyMode: return { "Stereo", "Ping-pong" };
        default: break;
    }
    auto names = spec (i).choices;
    if (i >= Mod1_Src && i < Mod1_Src + kNumModSlots * kModSlotParamCount)
        for (auto& n : names) n = n.replace ("WT Pos", "Position");
    return names;
}

static bool isPan (int i) { return i == OscA_Pan || i == OscB_Pan; }

juce::String displayText (State& s, int i)
{
    const auto& sp = spec (i);
    const float v = plainValue (s, i);
    const int n = juce::roundToInt (v);
    if (sp.type == ParamType::Choice) return displayChoices (i)[n];
    if (sp.type == ParamType::Bool) return v >= 0.5f ? "On" : "Off";
    const juce::String minus = juce::String::charToString (0x2212);
    const auto sign = [&] (const juce::String& magnitude, bool isZero) { return (isZero ? juce::String() : v < 0 ? minus : juce::String ("+")) + magnitude; };
    if (isPan (i))
    {
        const int p = juce::roundToInt (std::abs (v) * 100.0f);
        return p == 0 ? juce::String ("Centre") : juce::String (p) + (v < 0 ? " L" : " R");
    }
    if (sp.type == ParamType::Int)
    {
        if (sp.minValue < 0) return sign (juce::String (std::abs (n)), n == 0);
        return juce::String (n) + (i == BendRange ? " st" : "");
    }
    const juce::String unit (sp.unit);
    if (i == FltVowel)
    {
        const float x = v * 4.0f;
        const int a = std::min (3, (int) x);
        const juce::String vowels ("AEIOU");
        const float f = x - (float) a;
        return f < 0.1f ? vowels.substring (a, a + 1) : f > 0.9f ? vowels.substring (a + 1, a + 2) : vowels.substring (a, a + 1) + " - " + vowels.substring (a + 1, a + 2);
    }
    if (unit == "dB") return sign (juce::String (std::abs (v), 1) + " dB", std::abs (v) < 0.05f);
    if (unit == "ct") return sign (juce::String (std::abs (n)) + " ct", n == 0);
    if (unit == "st") return sign (juce::String (std::abs (v), 1) + " st", std::abs (v) < 0.05f);
    if (unit == "q") return juce::String (v, 2);
    if (unit.isNotEmpty()) return parameter (s, i).getCurrentValueAsText();
    const int pct = juce::roundToInt (v * 100.0f);
    return sp.minValue < 0 ? sign (juce::String (std::abs (pct)) + " %", pct == 0) : juce::String (pct) + " %";
}

bool parseDisplayText (int i, const juce::String& typed, float& plain)
{
    const auto& sp = spec (i);
    auto s = typed.trim().replaceCharacter ((juce::juce_wchar) 0x2212, '-').replaceCharacter (',', '.').toLowerCase();
    if (sp.type == ParamType::Choice)
    {
        auto names = displayChoices (i);
        for (auto& n : names) n = n.replaceCharacter ((juce::juce_wchar) 0x2212, '-').toLowerCase();
        if (const int exact = names.indexOf (s); exact >= 0) { plain = (float) exact; return true; }   // "1/8" before "1/8D"
        for (int k = 0; k < names.size(); ++k)
            if (names[k].startsWith (s) && s.isNotEmpty()) { plain = (float) k; return true; }
        return false;
    }
    if (isPan (i) && s.startsWith ("c")) { plain = 0; return true; }
    if (i == FltVowel && s.isNotEmpty() && juce::String ("aeiou").containsChar (s[0])) { plain = (float) juce::String ("aeiou").indexOfChar (s[0]) / 4.0f; return true; }
    if (s.startsWith ("q")) s = s.substring (1).trim();
    if (! s.containsAnyOf ("0123456789")) return false;
    float v = s.getFloatValue();
    const juce::String unit (sp.unit);
    if (unit == "Hz") { if (s.contains ("k")) v *= 1000.0f; }
    else if (unit == "s") { if (s.contains ("m") || (! s.contains ("s") && v > sp.maxValue)) v *= 0.001f; }   // "250" means milliseconds
    else if (unit.isEmpty() && sp.type == ParamType::Float) { v *= 0.01f; if (isPan (i) && s.contains ("l")) v = -std::abs (v); }
    plain = juce::jlimit (sp.minValue, sp.maxValue, v);
    return true;
}

// ---------------------------------------------------------------------------------------------- base
ParamControl::ParamControl (State& s, int i, const juce::String& c) : state (s), index (i), caption (c)
{
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    setTitle (spec (i).name);
}

ParamControl::~ParamControl() { if (dragging) param().endChangeGesture(); }

void ParamControl::bind (int i, const juce::String& c)
{
    if (i == index && c == caption) return;
    if (dragging) { dragging = false; param().endChangeGesture(); }
    closeEditor();
    index = i;
    caption = c;
    norm = -1.0f;
    setTitle (spec (i).name);
    refresh();
}

void ParamControl::refresh()
{
    const float n = param().getValue();
    if (juce::exactlyEqual (n, norm)) return;
    norm = n;
    valueText = displayText (state, index);
    repaint();
}

void ParamControl::setActive (bool a) { if (a != active) { active = a; repaint(); } }

juce::String ParamControl::getTooltip()
{
    const auto t = juce::SettableTooltipClient::getTooltip();
    return t.isNotEmpty() ? t : spec (index).name + ": " + valueText + "   (Shift: fine, double-click: reset)";
}

void ParamControl::setNorm (float n)
{
    if (onTouch) onTouch();
    param().beginChangeGesture();
    param().setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, n));
    param().endChangeGesture();
    refresh();
}

void ParamControl::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showMenu(); return; }
    if (drag == Drag::None || ! active) return;
    if (dragging) param().endChangeGesture();   // the last release never arrived
    dragging = true;
    dragNorm = param().getValue();
    last = e.position;
    param().beginChangeGesture();
}

void ParamControl::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    const float d = drag == Drag::Horizontal ? e.position.x - last.x : last.y - e.position.y;
    last = e.position;
    if (juce::exactlyEqual (d, 0.0f)) return;
    if (onTouch) onTouch();
    dragNorm = juce::jlimit (0.0f, 1.0f, dragNorm + d / dragPixels * (e.mods.isShiftDown() ? 0.1f : 1.0f));
    param().setValueNotifyingHost (dragNorm);
    refresh();
}

void ParamControl::mouseUp (const juce::MouseEvent&)
{
    if (! dragging) return;
    dragging = false;
    param().endChangeGesture();
}

void ParamControl::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    if (valueArea() != getLocalBounds() && valueArea().contains (e.getPosition())) typeValue();
    else setNorm (param().getDefaultValue());
}

void ParamControl::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (dragging || drag == Drag::None || ! active) return;
    const float move = (w.isReversed ? -w.deltaY : w.deltaY) * (e.mods.isShiftDown() ? 0.02f : 0.2f);
    if (juce::exactlyEqual (move, 0.0f)) return;
    const int steps = param().getNumSteps();
    setNorm (param().getValue() + (steps > 1 && steps < 50 ? (move > 0 ? 1.0f : -1.0f) / (float) (steps - 1) : move));
}

void ParamControl::showMenu()
{
    juce::PopupMenu m;
    juce::Component::SafePointer<ParamControl> safe (this);
    if (drag != Drag::None) m.addItem ("Type a value...", [safe] { if (safe != nullptr) safe->typeValue(); });
    m.addItem ("Reset to default", [safe] { if (safe != nullptr) safe->setNorm (safe->param().getDefaultValue()); });
    // The host's own entries for this parameter (automation, controllers), where it offers any.
    if (auto* ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
        if (auto* host = ed->getHostContext())
            if (auto menu = host->getContextMenuForParameter (&param()))
            {
                m.addSeparator();
                m.addSubMenu ("Host", menu->getEquivalentPopupMenu());
            }
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMousePosition().withDeletionCheck (*this));
}

void ParamControl::closeEditor()
{
    if (editor == nullptr) return;
    editor->onFocusLost = nullptr;
    if (editor->hasKeyboardFocus (true)) juce::Component::unfocusAllComponents();
    editor.reset();
    repaint();
}

// A field over `area` of `owner` that ends with Return, Escape or a click elsewhere. It must not be deleted inside its own callback.
static std::unique_ptr<juce::TextEditor> openField (juce::Component& owner, juce::Rectangle<int> area, const juce::String& start, std::function<void (const juce::String&)> accept, std::function<void()> close)
{
    auto e = std::make_unique<juce::TextEditor>();
    e->setFont (font (13.5f, true));
    e->setJustification (J::centred);
    e->setBorder ({ 0, 2, 0, 2 });
    owner.addAndMakeVisible (*e);
    e->setBounds (area);
    e->setText (start, false);
    e->selectAll();
    e->grabKeyboardFocus();
    juce::Component::SafePointer<juce::Component> safe (&owner);
    auto* raw = e.get();
    const auto later = [safe, close] { juce::MessageManager::callAsync ([safe, close] { if (safe != nullptr) close(); }); };
    const auto done = [safe, raw, accept, later] { if (safe != nullptr) { raw->onFocusLost = nullptr; accept (raw->getText()); } later(); };
    e->onReturnKey = done;
    e->onFocusLost = done;
    e->onEscapeKey = [raw, later] { raw->onFocusLost = nullptr; later(); };
    return e;
}

void ParamControl::typeValue()
{
    const auto a = valueArea();
    editor = openField (*this, a.withSizeKeepingCentre (std::min (getWidth(), std::max (54, a.getWidth())), 19), valueText.replaceCharacter ((juce::juce_wchar) 0x2212, '-'),
                        [this] (const juce::String& s) { if (float v = 0.0f; parseDisplayText (index, s, v)) setNorm (param().convertTo0to1 (v)); }, [this] { closeEditor(); });
    repaint();
}

void showChoices (juce::Component& owner, juce::Rectangle<int> area, State& state, int index)
{
    juce::PopupMenu m;
    const auto items = displayChoices (index);
    const int now = juce::roundToInt (plainValue (state, index));
    for (int i = 0; i < items.size(); ++i)
        m.addItem (items[i], true, i == now, [&state, index, i] { setOnce (state, index, (float) i); });
    m.setLookAndFeel (&owner.getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (owner).withDeletionCheck (owner).withTargetScreenArea (owner.localAreaToGlobal (area)));
}

// ---------------------------------------------------------------------------------------------- knobs
void drawPointer (juce::Graphics& g, juce::Point<float> c, float d, float norm, float alpha)
{
    const float a = juce::MathConstants<float>::pi * (1.25f + 1.5f * norm), r = d * 0.475f - 4.0f;
    const juce::Point<float> dir (std::sin (a), -std::cos (a));
    const juce::Line<float> line (c + dir * (r * 0.44f), c + dir * (r * 0.96f));
    const float w = d < 50 ? 4.2f : d < 90 ? 4.6f : 5.6f;
    g.setColour (juce::Colours::black.withAlpha (0.35f * alpha));
    g.drawLine ({ line.getStart().translated (0.6f, 1.0f), line.getEnd().translated (0.6f, 1.0f) }, w);
    g.setColour (juce::Colour (0xffe9e8df).withAlpha (alpha));
    g.drawLine (line, w);
}

Knob::Knob (State& s, int p, const juce::String& c, juce::Point<int> at, int d, int w) : ParamControl (s, p, c), diameter (d), width (w)
{
    place (at);
    refresh();
}

void Knob::place (juce::Point<int> at)
{
    const int r = juce::roundToInt ((float) diameter * 0.565f) + 2, below = diameter < 60 ? 32 : 40;
    setBounds (juce::Rectangle<int>::leftTopRightBottom (at.x - width / 2, at.y - r, at.x + width / 2, at.y + r + below));
    centre = at - getPosition();
}

juce::Rectangle<int> Knob::nameArea() const
{
    const int top = centre.y + juce::roundToInt ((float) diameter * 0.565f);
    return { 0, top + (diameter < 60 ? 2 : 4), getWidth(), diameter < 60 ? 15 : 18 };
}

juce::Rectangle<int> Knob::valueArea() const { return { 0, nameArea().getBottom(), getWidth(), diameter < 60 ? 15 : 18 }; }

void Knob::refresh()
{
    if (mode >= 0)
        if (const int m = juce::roundToInt (plainValue (state, mode)); m != modeValue)
        {
            modeValue = m;
            setActive (m != 0 && ! off);
            repaint();
        }
    ParamControl::refresh();
}

void Knob::setOff (bool o)
{
    if (o == off) return;
    off = o;
    setActive (! off && (mode < 0 || modeValue != 0));
    repaint();
}

void Knob::setMacroMark (bool m) { if (m != mark) { mark = m; repaint(); } }

void Knob::setTarget (const juce::String& shown, const juce::String& all)
{
    if (shown == target) return;
    target = shown;
    setTooltip (all.isEmpty() ? juce::String() : caption + " moves: " + all);
    repaint();
}

void Knob::mouseDown (const juce::MouseEvent& e)
{
    if (off && ! e.mods.isPopupMenu()) return;
    if (mode >= 0 && ! e.mods.isPopupMenu() && (! active || nameArea().contains (e.getPosition()))) { showChoices (*this, nameArea(), state, mode); return; }
    ParamControl::mouseDown (e);
}

void Knob::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (mode >= 0 && (! active || nameArea().contains (e.getPosition()))) return;
    if (! onRename || ! nameArea().contains (e.getPosition())) { ParamControl::mouseDoubleClick (e); return; }
    nameEditor = openField (*this, nameArea().reduced (20, 0).expanded (0, 1), caption, [this] (const juce::String& s) { onRename (s.trim()); },
                            [this] { nameEditor->onFocusLost = nullptr; if (nameEditor->hasKeyboardFocus (true)) juce::Component::unfocusAllComponents(); nameEditor.reset(); repaint(); });
}

void Knob::paint (juce::Graphics& g)
{
    const auto c = centre.toFloat();
    const float a = active ? 1.0f : 0.32f;
    if (! active && cap > 0)
    {
        g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xff434343), c.y - cap, juce::Colour (0xff303030), c.y + cap));
        g.fillEllipse (juce::Rectangle<float> (c, c).expanded (cap));
    }
    drawPointer (g, c, (float) diameter, norm, a);
    const bool big = diameter >= 60, hot = isMouseOverOrDragging() && active;
    const auto n = nameArea().toFloat();
    const float size = big ? 15.5f : 13.0f;
    if (mode >= 0)
    {
        const auto s = modeValue > 0 ? displayChoices (mode)[modeValue] : juce::String (caption);
        const float w = textWidth (s, size) + 12, x = n.getCentreX() - w * 0.5f;
        const auto col = colours::ink.withAlpha (off ? 0.4f : active || isMouseOver() ? 1.0f : 0.6f);
        text (g, s, n.withX (x).withWidth (w - 8), col, J::centredLeft, size);
        chevron (g, { x + w - 2, n.getCentreY() + 1 }, col.withMultipliedAlpha (0.7f));
        text (g, modeValue > 0 ? valueText : juce::String ("Off"), valueArea().toFloat(), hot ? colours::ink : colours::soft.withAlpha (off ? 0.45f : 1.0f), J::centred, 12.5f);
        return;
    }
    text (g, caption, n, colours::ink.withAlpha (active ? 1.0f : 0.4f), J::centred, size, big);
    if (mark)
    {
        const float x = n.getCentreX() - textWidth (caption, size, big) * 0.5f - 7;
        g.setColour (colours::macro);
        g.fillEllipse (x - 2, n.getCentreY() - 1.5f, 4, 4);
    }
    const auto v = target.isEmpty() ? valueText : target + "   " + valueText;
    text (g, v, valueArea().toFloat(), hot ? colours::ink : colours::soft.withAlpha (active ? 1.0f : 0.45f), J::centred, big ? 14.0f : 12.5f);
}

// ---------------------------------------------------------------------------------------------- faders
Fader::Fader (State& s, juce::Rectangle<int> slot) : ParamControl (s, AmpA), slotHeight (slot.getHeight())
{
    setBounds (slot.getX() - 29, slot.getY() - kTop, 58, slotHeight + kTop + 36);
    dragPixels = (float) (slotHeight - 18);
}

void Fader::setParam (int i, const juce::String& c)
{
    used = i >= 0;
    setInterceptsMouseClicks (used, false);
    if (used) bind (i, c);
    repaint();
}

void Fader::paint (juce::Graphics& g)
{
    if (! used) return;
    const float cx = (float) getWidth() * 0.5f, y = (float) (kTop + slotHeight - 9) - (float) (slotHeight - 18) * norm;
    skin->drawPart (g, Skin::FaderCap, { cx, y });
    auto r = valueArea().toFloat().withTrimmedTop (4);
    text (g, caption, r.removeFromTop (16), colours::ink, J::centred, 13);
    text (g, valueText, r.removeFromTop (15), isMouseOverOrDragging() ? colours::ink : colours::soft, J::centred, 12);
}

// ---------------------------------------------------------------------------------------------- in the displays
Pick::Pick (State& s, int p, juce::Colour c, float fontSize, bool isBold) : ParamControl (s, p), colour (c), size (fontSize), bold (isBold)
{
    drag = Drag::None;
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    refresh();
}

void Pick::refresh()
{
    const auto before = valueText;
    ParamControl::refresh();
    if (drawn >= 0)
        if (const auto w = plainValue (state, drawn) >= 0.5f ? juce::String ("Drawn") : displayText (state, index); w != valueText) { valueText = w; repaint(); }
    if (words.size() == 2) if (const auto w = words[norm >= 0.5f ? 1 : 0]; w != valueText) { valueText = w; repaint(); }
    if (valueText != before && onWidth) onWidth (idealWidth());
}

int Pick::idealWidth() const { return juce::roundToInt (textWidth (valueText, size, bold)) + 22; }

void Pick::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const bool list = spec (index).type == ParamType::Choice;
    const float w = std::min (textWidth (valueText, size, bold) + 1, r.getWidth() - (list ? 15.0f : 0.0f));
    text (g, valueText, r.withWidth (w), isMouseOver() ? colour.interpolatedWith (juce::Colours::white, 0.6f) : colour, J::centredLeft, size, bold);
    if (list) chevron (g, { w + 9, r.getCentreY() + 1 }, isMouseOver() ? colours::text : colours::dim);
}

void Pick::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showMenu(); return; }
    if (onTouch) onTouch();
    if (spec (index).type == ParamType::Bool) { setNorm (norm >= 0.5f ? 0.0f : 1.0f); return; }
    if (switches.empty() && drawn < 0) { showChoices (*this, getLocalBounds(), state, index); return; }
    juce::PopupMenu m;
    const auto items = displayChoices (index);
    for (int i = 0; i < items.size(); ++i)
        m.addItem (items[i], true, i == juce::roundToInt (plainValue (state, index)) && (drawn < 0 || plainValue (state, drawn) < 0.5f),
                   [this, i] { setOnce (state, index, (float) i); if (drawn >= 0) setOnce (state, drawn, 0.0f); });
    if (drawn >= 0)
        m.addItem ("Drawn...", true, plainValue (state, drawn) >= 0.5f, [this] { setOnce (state, drawn, 1.0f); if (onEdit) onEdit(); });
    if (! switches.empty()) m.addSeparator();
    for (const auto& [p, name] : switches)
        m.addItem (name, true, plainValue (state, p) >= 0.5f, [this, p = p] { setOnce (state, p, plainValue (state, p) >= 0.5f ? 0.0f : 1.0f); });
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withDeletionCheck (*this));
}

void ValueField::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (colours::well);
    g.fillRoundedRectangle (r, 3);
    text (g, valueText, r.reduced (11, 0), isMouseOverOrDragging() ? colours::ink : colours::text, J::centredLeft, 14);
    if (isList()) chevron (g, { r.getRight() - 15, r.getCentreY() + 1 }, colours::dim);
}

void ValueField::mouseDown (const juce::MouseEvent& e)
{
    if (isList() && ! e.mods.isPopupMenu()) showChoices (*this, getLocalBounds(), state, index);
    else ParamControl::mouseDown (e);
}

AmountSlider::AmountSlider (State& s, int p) : ParamControl (s, p), colour (colours::macro)
{
    drag = Drag::Horizontal;
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    refresh();
}

void AmountSlider::paint (juce::Graphics& g)
{
    const float w = (float) lineWidth(), y = (float) getHeight() * 0.5f, x = norm * w, a = active ? 1.0f : 0.35f;
    g.setColour (colours::track);
    g.fillRoundedRectangle (0, y - 2, w, 4, 2);
    g.setColour (colour.withAlpha (a));
    g.fillRoundedRectangle (std::min (x, w * 0.5f), y - 2, std::abs (x - w * 0.5f), 4, 2);
    g.setColour (colours::text.withAlpha (a));
    g.fillRoundedRectangle (juce::jlimit (0.0f, w - 6, x - 3), y - 7, 6, 14, 2);
    text (g, valueText, valueArea().toFloat(), colours::text.withAlpha (a), J::centredRight, 15);
}

// ---------------------------------------------------------------------------------------------- keys and buttons
Key::Key (const juce::String& name, juce::Rectangle<int> r, Glyph gl) : label (name), glyph (gl)
{
    setBounds (r.expanded (2));
    setTitle (name);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void Key::setLit (bool on) { if (on != lit) { lit = on; repaint(); } }

void Key::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (2);
    if (lit)
    {
        if (r.getWidth() < 100) skin->drawPart (g, Skin::SmallLamp, { r.getRight() - 13, r.getCentreY() });
        else skin->drawPart (g, Skin::Lamp, { r.getRight() - 17.5f, r.getCentreY() });
    }
    if (down || isMouseOver())
    {
        g.setColour (down ? juce::Colours::black.withAlpha (0.3f) : juce::Colours::white.withAlpha (0.045f));
        g.fillRoundedRectangle (r, 4);
    }
    const auto t = r.translated (0, down ? 1.0f : 0.0f);
    if (glyph != Word) { arrow (g, t.getCentre(), glyph == Next, colours::ink); return; }
    const bool narrow = r.getWidth() < 70;
    const float space = r.getWidth() - (narrow ? 7.0f : 11.0f) - (narrow ? 20.0f : 26.0f);
    float size = narrow ? 12.0f : fontSize;
    if (textWidth (label, size) > space + 3) size = 13.0f;
    text (g, label, t.withTrimmedLeft (narrow ? 7 : 11), colours::ink, J::centredLeft, size);
}

void Key::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    down = true;
    repaint();
    if (onPress) onPress();
}

SwitchKey::SwitchKey (State& s, int p, const juce::String& name, juce::Rectangle<int> r) : Key (name, r), state (s), index (p)
{
    onPress = [this] { setOnce (state, index, isLit() ? 0.0f : 1.0f); refresh(); };
    refresh();
}

void SwitchKey::refresh() { setLit (plainValue (state, index) >= 0.5f); }

void TextButton::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    if (menu)
    {
        const float w = std::min (textWidth (label, size) + 1, r.getWidth() - 14);
        const auto c = isMouseOver() ? colours::ink : colour;
        text (g, label, r.withWidth (w), c, J::centredLeft, size);
        chevron (g, { w + 8, r.getCentreY() + 1 }, c.withMultipliedAlpha (0.8f));
        return;
    }
    if (well)
    {
        g.setColour (colours::well);
        g.fillRoundedRectangle (r, 3);
        text (g, label, r.reduced (11, 0), isMouseOver() ? colours::ink : colours::text, J::centredLeft, size);
        chevron (g, { r.getRight() - 15, r.getCentreY() + 1 }, colours::dim);
        return;
    }
    if (! isEnabled())
    {
        if (fill) { g.setColour (colours::button); g.fillRoundedRectangle (r, 3); }
        text (g, label, r, colours::faint, J::centred, size, fill);
        return;
    }
    if (fill)
    {
        g.setColour (on ? colours::ink : isMouseOver() ? colours::raised : colours::button);
        g.fillRoundedRectangle (r, 3);
    }
    text (g, label, r, on && fill ? juce::Colour (0xff0c0d0e) : on || isMouseOver() ? colours::text : fill ? colours::text : colours::dim, J::centred, size, fill);
}
} // namespace volt::ui
