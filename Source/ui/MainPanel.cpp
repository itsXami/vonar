#include "MainPanel.h"

namespace volt::ui
{
using J = juce::Justification;

void Page::paint (juce::Graphics& g)
{
    for (const auto& t : titles) text (g, t.text, { (float) t.at.x, (float) t.at.y - 15, 240, 20 }, colours::ink, J::centredLeft, 15, true);
}

// ---------------------------------------------------------------------------------------------- modulation connections
static juce::Colour sourceColour (int source)
{
    switch (source)
    {
        case choices::SrcNone:                              return colours::dim;
        case choices::SrcLfo1: case choices::SrcLfo2:       return colours::mod;
        case choices::SrcFilterEnv: case choices::SrcModEnv: return colours::env;
        case choices::SrcMacro1: case choices::SrcMacro2: case choices::SrcMacro3: case choices::SrcMacro4: return colours::macro;
        default:                                            return colours::filter;
    }
}

Connection::Connection (State& s, int n)
    : state (s), slot (n), first (Mod1_Src + n * kModSlotParamCount), from (s, first, colours::dim, 15, true), to (s, first + 1, colours::text, 15), amount (s, first + 2)
{
    setInterceptsMouseClicks (false, true);
    setBounds (place::matrix.getX() + 16, place::matrix.getY() + 13 + n * 37, place::matrix.getWidth() - 32, 37);
    from.setBounds (34, 4, 124, 30);
    to.setBounds (160, 4, 140, 30);
    amount.setBounds (304, 2, getWidth() - 304, 34);
    addAndMakeVisible (from);
    addChildComponent (to);
    addChildComponent (amount);
    refresh();
}

void Connection::refresh()
{
    from.refresh();
    to.refresh();
    amount.refresh();
    const int a = juce::roundToInt (plainValue (state, first)), b = juce::roundToInt (plainValue (state, first + 1));
    const bool on = (a != choices::SrcLfo1 && a != choices::SrcLfo2) || plainValue (state, Lfo1_On + a - choices::SrcLfo1) >= 0.5f;
    if (a == source && b == target && on == live) return;
    live = on;
    source = a;
    target = b;
    from.setColour (on ? sourceColour (a) : colours::dim);
    amount.setColour (on ? sourceColour (a) : colours::dim);
    to.setColour (b == choices::DstNone || ! on ? colours::dim : colours::text);
    const bool used = a != choices::SrcNone || b != choices::DstNone;
    to.setVisible (used);
    amount.setVisible (used);
    amount.setActive (a != choices::SrcNone && b != choices::DstNone && on);
}

void Connection::paint (juce::Graphics& g)
{
    if (slot > 0)
    {
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.fillRect (0, 0, getWidth(), 1);
    }
    text (g, juce::String (slot + 1), { 0, 2, 20, 34 }, colours::dim, J::centredRight, 13);
}

// ---------------------------------------------------------------------------------------------- panel
class MainPanel::Logo final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Logo() { setMouseCursor (juce::MouseCursor::PointingHandCursor); setTooltip ("About Vonar"); setTitle ("About Vonar"); }
    std::function<void()> onPress;
    void paint (juce::Graphics& g) override { drawLogo (g, { 0, 6 }, 20, colours::ink, colours::macro); }
    void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) onPress(); }
};

template <typename T, typename... Args> T& MainPanel::add (Page& page, Args&&... args)
{
    auto c = std::make_unique<T> (std::forward<Args> (args)...);
    auto& ref = *c;
    page.addAndMakeVisible (ref);
    if constexpr (std::is_base_of_v<ParamControl, T>) page.controls.push_back (&ref);
    if constexpr (std::is_same_v<SwitchKey, T>) page.switches.push_back (&ref);
    page.owned.push_back (std::move (c));
    return ref;
}

Knob& MainPanel::knob (Page& page, int param, const juce::String& caption, juce::Point<int> centre, int diameter, int width, int target)
{
    auto& k = add<Knob> (page, state, param, caption, centre, diameter, width);
    if (target >= 0) targets[(size_t) target].push_back (&k);
    return k;
}

static juce::Rectangle<int> contents (juce::Rectangle<int> display, int top = 0) { return display.reduced (12, 10).withTrimmedTop (top); }

void MainPanel::buildSynth()
{
    using namespace choices;
    for (int o = 0; o < 2; ++o)
    {
        const int b = OscA_Table + o * kOscParamCount;
        synth.titles.push_back ({ { 36, place::row (o) + 10 }, o == 0 ? "Osc A" : "Osc B" });
        auto& onOff = add<TextButton> (synth, "On");
        onOff.setBounds (36 + 43, place::row (o) + 10 - 14, 36, 20);
        onOff.setTooltip (juce::String (o == 0 ? "Switch Osc A" : "Switch Osc B") + " on or off. Its settings stay");
        onOff.onPress = [this, o] { switchOsc (o); };
        auto& view = add<WavetableView> (synth, state, o);
        view.setBounds (contents (place::wide (o)).withTop (place::wide (o).getY() + 6));
        tables.push_back (&view);
        auto& table = add<Pick> (synth, state, b, colours::text, 14.0f);
        table.setBounds (contents (place::wide (o)).withHeight (20).translated (0, -4));
        auto& position = knob (synth, b + 1, "Position", place::position (o), place::kLarge, 100, o == 0 ? DstPosA : DstPosB);
        position.setCap (28.2f);
        auto& warp = knob (synth, b + 10, "Warp", place::oscKnob (o, 0, 0), place::kSmall, 62, o == 0 ? DstWarpA : DstWarpB);
        warp.setMode (b + 9);
        warp.setTooltip ("Warp: click the name to choose Sync, Bend, Squeeze, Mirror, Quantize, FM or RM from the other oscillator");
        auto& level = knob (synth, b + 5, "Level", place::oscKnob (o, 0, 1), place::kSmall, 60, o == 0 ? DstLevelA : DstLevelB);
        std::vector<Knob*> knobs { &position, &warp, &knob (synth, b + 6, "Pan", place::oscKnob (o, 0, 2), place::kSmall, 60, o == 0 ? DstPanA : DstPanB) };
        knobs.push_back (&knob (synth, b + 7, "Unison", place::oscKnob (o, 0, 3), place::kSmall, 60));
        knobs.push_back (&knob (synth, b + 2, "Octave", place::oscKnob (o, 1, 0), place::kSmall, 60));
        knobs.push_back (&knob (synth, b + 3, "Semi", place::oscKnob (o, 1, 1), place::kSmall, 60));
        knobs.push_back (&knob (synth, b + 4, "Fine", place::oscKnob (o, 1, 2), place::kSmall, 60));
        auto& string = add<SwitchKey> (synth, state, b + 8, "String", place::stringKey (o));
        string.setTooltip ("Plucked string: the wavetable becomes the shape of the pluck");
        oscParts[o] = { &onOff, &level, &table, &string, std::move (knobs) };
    }

    synth.titles.push_back ({ { place::filter.getX(), place::row (0) + 10 }, "Filter" });
    response = &add<FilterResponseView> (synth, state);
    response->setBounds (contents (place::filter, 16));
    add<Pick> (synth, state, FltType, colours::text, 14.0f).setBounds (contents (place::filter).withHeight (20).translated (0, -4));
    knob (synth, FltCutoff, "Cutoff", place::cutoff, place::kLarge, 100, DstCutoff);
    knob (synth, FltRes, "Resonance", place::filterKnob (0, 0), place::kSmall, 72, DstRes);
    knob (synth, FltDrive, "Drive", place::filterKnob (0, 1), place::kSmall, 72, DstDrive);
    knob (synth, FltEnvAmt, "Env amount", place::filterKnob (0, 2), place::kSmall, 72);
    knob (synth, FltKeyTrack, "Keytrack", place::filterKnob (1, 0), place::kSmall, 72);
    vowel = &knob (synth, FltVowel, "Vowel", place::filterKnob (1, 1), place::kSmall, 72, DstFormant);

    synth.titles.push_back ({ { place::envelope.getX(), place::row (1) + 10 }, "Envelopes" });
    shownEnvelope = &add<EnvelopeView> (synth, state);
    shownEnvelope->setBounds (contents (place::envelope));
    envelopes.push_back (shownEnvelope);
    for (int i = 0; i < 4; ++i)
    {
        faders[i] = &add<Fader> (synth, state, place::fader (i));
        envelopeKeys.push_back (std::make_unique<Key> (juce::StringArray { "Amp", "Filter", "Mod", "Pitch" }[i], place::envelopeKey (i)));
        envelopeKeys.back()->onPress = [this, i] { setEnvelope (i); };
        synth.addAndMakeVisible (*envelopeKeys.back());
    }

    for (int l = 0; l < 2; ++l)
    {
        const int b = Lfo1_Shape + l * kLfoParamCount;
        const auto d = place::lfo (l);
        auto& view = add<LfoView> (synth, state, l);
        view.setBounds (contents (d, 14));
        view.onPress = [this, l] { showLfo (l); };
        lfos[0].push_back (&view);
        auto& shape = add<Pick> (synth, state, b, colours::dim, 13.0f);
        shape.setSwitches ({ { b + 1, "Rate in note lengths" }, { b + 5, "Start again with every note" }, { Lfo1_Once + l, "Play once per note" } });
        shape.setDrawing (Lfo1_Drawn + l, [this, l] { showLfo (l); });
        shape.setBounds (d.getX() + 10, d.getY() + 4, 96, 18);
        rates[0][l] = &knob (synth, b + 2, "Rate", place::lfoKnob (l, 0), place::kSmall, 60);
        addLfo (synth, l, { d.getX(), 484 }, knob (synth, b + 4, "Depth", place::lfoKnob (l, 1), place::kSmall, 60), shape);
    }

    struct Small { int param; const char* name; const char* title; int target; };
    const Small strip[] = { { UniDetune, "Detune", "Unison", DstDetune }, { UniSpread, "Spread", nullptr, -1 }, { SubLevel, "Sub", nullptr, DstSubLevel }, { NoiseLevel, "Noise", nullptr, DstNoiseLevel },
                            { StrDecay, "Decay", "String", -1 }, { StrTone, "Tone", nullptr, -1 }, { Glide, "Glide", "Voice", -1 }, { BendRange, "Bend", nullptr, -1 },
                            { ArpOct, "Octaves", "Arp", -1 }, { ArpGate, "Gate", nullptr, -1 } };
    for (int i = 0; i < 10; ++i)
    {
        auto& k = knob (synth, strip[i].param, strip[i].name, place::stripKnob (i), place::kSmall, 56, strip[i].target);
        if (strip[i].title != nullptr) synth.titles.push_back ({ { place::stripKnob (i).x - 19, 484 }, strip[i].title });
        if (strip[i].param == StrDecay) strings[0] = &k;
        if (strip[i].param == StrTone) strings[1] = &k;
        if (strip[i].param == BendRange) k.setTooltip ("How far the pitch wheel bends, in semitones");
    }
    synth.titles.push_back ({ { place::stripKnob (2).x - 19, 484 }, "Sub" });
    add<Pick> (synth, state, SubShape, colours::soft, 13.5f).setBounds (place::stripKnob (2).x + 11, 469, 84, 20);

    const auto v = place::voice;
    const auto line = [&] (int i) { return juce::Rectangle<int> (v.getX() + 11, v.getY() + 5 + i * 19, v.getWidth() - 14, 19); };
    add<Pick> (synth, state, VoiceMode, colours::text, 13.5f).setBounds (line (0));
    arpOn = &add<Pick> (synth, state, ArpOn, colours::dim, 13.5f);
    arpOn->setWords ("Arp off", "Arp on");
    arpOn->setBounds (line (1));
    add<Pick> (synth, state, ArpMode, colours::text, 13.5f).setBounds (line (2));
    add<Pick> (synth, state, ArpRate, colours::text, 13.5f).setBounds (line (3));
}

void MainPanel::addLfo (Page& page, int l, juce::Point<int> title, Knob& depth, Pick& shape)
{
    const auto lfoName = "LFO " + juce::String (l + 1);
    const int tabOf = &page == &synth ? 0 : 1;
    page.titles.push_back ({ title, lfoName });
    auto& onOff = add<TextButton> (page, "On");
    onOff.setBounds (title.x + 43, title.y - 14, 36, 20);
    onOff.setTooltip ("Switch " + lfoName + " on or off. Its shape and connections stay");
    onOff.onPress = [this, l] { setOnce (state, Lfo1_On + l, isLfoOn (l) ? 0.0f : 1.0f); refresh(); };
    lfoParts[tabOf][l] = { &onOff, &depth, &shape, tabOf == 0 ? colours::dim : colours::text, {} };
    const float cap = tabOf == 0 ? 12.4f : 28.2f;
    depth.setCap (cap);
    rates[tabOf][l]->setCap (cap);
}

void MainPanel::buildMod()
{
    for (int l = 0; l < 2; ++l)
    {
        const int b = Lfo1_Shape + l * kLfoParamCount;
        auto& view = add<LfoView> (mod, state, l);
        view.setBounds (contents (place::wide (l), 20));
        view.onPress = [this, l] { showLfo (l); };
        lfos[1].push_back (&view);
        auto& shape = add<Pick> (mod, state, b, colours::text, 14.0f);
        shape.setBounds (contents (place::wide (l)).withHeight (20).withWidth (100).translated (0, -4));
        shape.setDrawing (Lfo1_Drawn + l, [this, l] { showLfo (l); });
        rates[1][l] = &knob (mod, b + 2, "Rate", place::modKnob (l, 0), place::kLarge, 104);
        addLfo (mod, l, { 36, place::row (l) + 10 }, knob (mod, b + 4, "Depth", place::modKnob (l, 1), place::kLarge, 104), shape);
        auto& sync = add<SwitchKey> (mod, state, b + 1, "Sync", place::modKey (l, 0));
        sync.setTooltip ("The rate is a note length and follows the tempo of the song");
        auto& retrigger = add<SwitchKey> (mod, state, b + 5, "Retrigger", place::modKey (l, 1));
        retrigger.setTooltip ("The LFO starts again with every note");
        lfoParts[1][l].keys = { &sync, &retrigger };
    }
    mod.titles.push_back ({ { 36, 484 }, "Mod envelope" });
    auto& view = add<EnvelopeView> (mod, state);
    view.setBounds (contents (place::modEnvelope));
    view.setMode (EnvelopeView::Mod);
    envelopes.push_back (&view);
    for (int i = 0; i < 4; ++i) add<Fader> (mod, state, place::modFader (i)).setParam (MenvA + i, juce::String ("ADSR").substring (i, i + 1));
    mod.titles.push_back ({ { place::matrix.getX(), place::row (0) + 10 }, "Connections" });
    for (int m = 0; m < kNumModSlots; ++m) connections.push_back (&add<Connection> (mod, state, m));
}

void MainPanel::buildRow()
{
    row.titles = { { { 36, 618 }, "Macros" }, { { place::output.getX(), 618 }, "Output" } };
    for (int m = 0; m < kNumMacros; ++m)
    {
        macros[m] = &knob (row, Macro1 + m, presets.getMacroLabel (m), place::macro (m), place::kMacro, 176);
        macros[m]->onRename = [this, m] (const juce::String& s) { if (s.isNotEmpty()) presets.setMacroLabel (m, s); };
    }
    knob (row, OutGain, "Level", place::level, place::kMacro, 176);
    auto inside = contents (place::output);
    meter = &add<LevelMeter> (row);
    meter->setBounds (inside.removeFromRight (20));
    meter->pull = [this] (int channel) { return processor.takeOutputPeak (channel); };
    scope = &add<ScopeView> (row);
    scope->setBounds (inside.withTrimmedRight (14));
    scope->pull = [this] (float* out, int n) { return processor.pullScope (out, n); };
    for (auto* c : { (juce::Component*) meter, (juce::Component*) scope }) c->setInterceptsMouseClicks (false, false);
}

MainPanel::MainPanel (VoltAudioProcessor& p)
    : processor (p), state (p.apvts), presets (p.getPresetManager()), rack (p.apvts), logo (std::make_unique<Logo>())
{
    setOpaque (true);
    setSize (kWidth, kHeight);
    for (auto* page : { &synth, &mod, &row }) page->setBounds (getLocalBounds());
    buildSynth();
    buildMod();
    buildRow();
    for (auto& [target, k] : rack.macroTargets) targets[(size_t) target].push_back (k);
    addChildComponent (synth);
    addChildComponent (mod);
    addChildComponent (rack);
    addAndMakeVisible (row);
    links.setBounds (getLocalBounds());
    addAndMakeVisible (links);
    for (int l = 0; l < 2; ++l)
    {
        grips.push_back (std::make_unique<LfoGrip> (l, juce::Point<int> (place::lfo (l).getX() + 98, 479)));
        grips.back()->onDrag = [this] (int lfo, juce::Point<float> at) { dragLfo (lfo, at); };
        grips.back()->onDrop = [this] (int lfo, juce::Point<float> at) { dropLfo (lfo, at); };
        addAndMakeVisible (*grips.back());
    }
    for (int m = 0; m < kNumModSlots; ++m)
    {
        dials.push_back (std::make_unique<AmountDial> (state, m));
        dials.back()->onShowAll = [this] { setTab (ModTab); };
        addChildComponent (*dials.back());
    }

    logo->setBounds (36, 30, 114, 32);
    logo->onPress = [this] { showAbout(); };
    addAndMakeVisible (*logo);
    scale.setMenu (colours::soft, 13.5f);
    scale.setBounds (170, 36, 66, 20);
    scale.setTooltip ("Size of the window");
    scale.onPress = [this] { showScaleMenu(); };
    addAndMakeVisible (scale);
    name.setBounds (place::name);
    name.onPress = [this] { showBrowser (browser == nullptr); };
    addAndMakeVisible (name);
    previous.setTooltip ("Previous preset in the chosen list");
    next.setTooltip ("Next preset in the chosen list");
    previous.onPress = [this] { name.step (-1); };
    next.onPress = [this] { name.step (1); };
    addAndMakeVisible (previous);
    addAndMakeVisible (next);
    for (int i = 0; i < 4; ++i)
    {
        head.push_back (std::make_unique<Key> (juce::StringArray { "Synth", "Mod", "Effects", "Save" }[i], place::head (i)));
        head.back()->onPress = [this, i] { if (i < 3) { showBrowser (false); showLfo (-1); setTab (i); } else showSave(); };
        addAndMakeVisible (*head.back());
    }
    setTab ((int) state.state.getProperty ("uiTab", 0));
    setEnvelope (0);
    refresh();
}

MainPanel::~MainPanel() = default;

void MainPanel::setTab (int t)
{
    tab = juce::jlimit (0, 2, t);
    synth.setVisible (tab == SynthTab);
    mod.setVisible (tab == ModTab);
    rack.setVisible (tab == FxTab);
    for (auto& g : grips) g->setVisible (tab == SynthTab);
    for (int i = 0; i < 3; ++i) head[(size_t) i]->setLit (i == tab);
    state.state.setProperty ("uiTab", tab, nullptr);
    refresh();
    repaint();
}

void MainPanel::setEnvelope (int env)
{
    envelope = juce::jlimit (0, 3, env);
    const int first[] = { AmpA, FenvA, MenvA };
    const char* letters[] = { "A", "D", "S", "R" };
    for (int i = 0; i < 4; ++i)
    {
        envelopeKeys[(size_t) i]->setLit (i == envelope);
        if (envelope < 3) faders[i]->setParam (first[envelope] + i, letters[i]);
        else faders[i]->setParam (i == 0 ? (int) PenvAmt : i == 1 ? (int) PenvDecay : -1, i == 0 ? "Amount" : "Decay");
    }
    shownEnvelope->setMode (envelope);
}

void MainPanel::refresh()
{
    name.refresh();
    if (browser != nullptr) browser->refresh();
    scale.setLabel (juce::String (juce::roundToInt (shownScale * 100.0)) + " %");

    // What each macro moves, and which knobs a macro moves.
    juce::StringArray moves[kNumMacros];
    std::array<bool, choices::NumModDests> marked {};
    for (int m = 0; m < kNumModSlots; ++m)
    {
        const int b = Mod1_Src + m * kModSlotParamCount;
        const int src = juce::roundToInt (plainValue (state, b)), dst = juce::roundToInt (plainValue (state, b + 1));
        if (src < choices::SrcMacro1 || src > choices::SrcMacro4 || dst <= choices::DstNone || dst >= choices::NumModDests || std::abs (plainValue (state, b + 2)) < 1.0e-4f) continue;
        moves[src - choices::SrcMacro1].addIfNotAlreadyThere (displayChoices (Mod1_Dst)[dst]);
        marked[(size_t) dst] = true;
    }
    for (size_t d = 0; d < targets.size(); ++d)
        for (auto* k : targets[d]) k->setMacroMark (marked[d]);
    for (int m = 0; m < kNumMacros; ++m)
    {
        macros[m]->setCaption (presets.getMacroLabel (m));
        const auto& list = moves[m];
        macros[m]->setTarget (list.isEmpty() ? juce::String ("not used") : list.size() == 1 ? list[0] : list[0] + " +" + juce::String (list.size() - 1), list.joinIntoString (", "));
    }

    for (auto* c : row.controls) c->refresh();
    refreshLinks();
    if (lfoEditor != nullptr) lfoEditor->refresh();
    scope->refresh();
    meter->refresh();
    if (tab == FxTab) { rack.refresh(); return; }

    auto& page = tab == SynthTab ? synth : mod;
    for (int l = 0; l < 2; ++l)
    {
        const int b = Lfo1_Shape + l * kLfoParamCount;
        rates[tab][l]->bind (plainValue (state, b + 1) >= 0.5f ? b + 3 : b + 2, "Rate");
        const auto& parts = lfoParts[tab][l];
        const bool on = isLfoOn (l);
        parts.onOff->setLabel (on ? "On" : "Off");
        parts.onOff->setOn (on);
        rates[tab][l]->setActive (on);
        parts.depth->setActive (on);
        parts.shape->setColour (on ? parts.colour : colours::faint);
        for (auto* k : parts.keys) k->setAlpha (on ? 1.0f : 0.5f);
        grips[(size_t) l]->setOn (on);
    }
    for (auto* c : page.controls) c->refresh();
    for (auto* k : page.switches) k->refresh();
    for (auto* v : lfos[tab]) v->refresh();
    for (auto* v : envelopes) v->refresh();
    if (tab == ModTab) { for (auto* c : connections) c->refresh(); return; }
    for (int o = 0; o < 2; ++o)
    {
        const auto& parts = oscParts[o];
        const bool on = isOscOn (o);
        parts.onOff->setLabel (on ? "On" : "Off");
        parts.onOff->setOn (on);
        parts.table->setColour (on ? colours::text : colours::faint);
        parts.string->setAlpha (on ? 1.0f : 0.5f);
        for (auto* k : parts.knobs) k->setOff (! on);
        parts.level->setOff (plainValue (state, OscA_On + o) < 0.5f);   // at 0 % it is the way back
        tables[(size_t) o]->refresh (on);
    }
    response->refresh();
    const auto isString = [this] (int o) { return juce::roundToInt (plainValue (state, OscA_Type + o * kOscParamCount)) == choices::String; };
    for (auto* k : strings) k->setActive (isString (0) || isString (1));
    vowel->setActive (juce::roundToInt (plainValue (state, FltType)) == choices::Formant);
    arpOn->setColour (plainValue (state, ArpOn) >= 0.5f ? colours::macro : colours::dim);
}

bool MainPanel::isOscHeard (int o) const
{
    const auto param = [this] (int osc, int i) { return plainValue (state, OscA_Table + osc * kOscParamCount + i); };
    if (param (o, 5) > 1.0e-4f) return true;
    for (int m = 0; m < kNumModSlots; ++m)
    {
        const int b = Mod1_Src + m * kModSlotParamCount;
        if (juce::roundToInt (plainValue (state, b)) != choices::SrcNone && juce::roundToInt (plainValue (state, b + 1)) == (o == 0 ? choices::DstLevelA : choices::DstLevelB)
            && std::abs (plainValue (state, b + 2)) > 1.0e-4f) return true;
    }
    const int warp = juce::roundToInt (param (1 - o, 9));
    return (warp == choices::WarpFM || warp == choices::WarpRM) && param (1 - o, 5) > 1.0e-4f;
}

// Most presets leave oscillator B at 0 %. That is "Off" as well, and switching it on must be heard.
void MainPanel::switchOsc (int o)
{
    const int level = OscA_Level + o * kOscParamCount;
    const bool on = ! isOscOn (o);
    if (on && ! isOscHeard (o)) setOnce (state, level, spec (OscA_Level).defaultValue);
    if (on != (plainValue (state, OscA_On + o) >= 0.5f)) setOnce (state, OscA_On + o, on ? 1.0f : 0.0f);
    refresh();
}

void MainPanel::paint (juce::Graphics& g) { skin->drawPlate (g, tab == SynthTab ? Skin::Synth : tab == ModTab ? Skin::Mod : Skin::Fx); }

void MainPanel::showBrowser (bool show)
{
    if (show == (browser != nullptr)) return;
    if (! show)
    {
        juce::Component::unfocusAllComponents();
        browser.reset();
        return;
    }
    showLfo (-1);
    browser = std::make_unique<Browser> (presets, filter);
    // Closing deletes the button that was pressed, so it waits for the end of the click.
    browser->onClose = [this] { juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainPanel> (this)] { if (safe != nullptr) safe->showBrowser (false); }); };
    addAndMakeVisible (*browser);
}

void MainPanel::showLfo (int lfo)
{
    if (lfo < 0) { lfoEditor.reset(); return; }
    showBrowser (false);
    if (lfoEditor != nullptr) { lfoEditor->setLfo (lfo); return; }
    lfoEditor = std::make_unique<LfoEditor> (state, drawings, lfo);
    lfoEditor->phase = [this] (int l) { const auto& e = processor.getEngine(); return e.isSounding() ? e.getLfoPhase (l) : -1.0f; };
    lfoEditor->onClose = [this] { juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainPanel> (this)] { if (safe != nullptr) safe->showLfo (-1); }); };
    addAndMakeVisible (*lfoEditor);
}

// ---------------------------------------------------------------------------------------------- LFOs on knobs
bool MainPanel::isShown (const Knob& k) const
{
    for (const juce::Component* c = &k; c != this; c = c->getParentComponent())
        if (c == nullptr || ! c->isVisible()) return false;
    return true;
}

juce::Point<float> MainPanel::middleOf (const Knob& k) const { return getLocalPoint (k.getParentComponent(), k.middle()).toFloat(); }

Knob* MainPanel::targetAt (juce::Point<float> at, int& target) const
{
    for (size_t d = 0; d < targets.size(); ++d)
        for (auto* k : targets[d])
            if (k->isActive() && isShown (*k) && at.getDistanceFrom (middleOf (*k)) < k->ringRadius() + 4)
            {
                target = (int) d;
                return k;
            }
    target = -1;
    return nullptr;
}

int MainPanel::findConnection (int source, int target) const
{
    int empty = -1;
    for (int m = kNumModSlots - 1; m >= 0; --m)
    {
        const int b = Mod1_Src + m * kModSlotParamCount;
        const int src = juce::roundToInt (plainValue (state, b)), dst = juce::roundToInt (plainValue (state, b + 1));
        if (src == source && dst == target) return m;
        if (src == choices::SrcNone && dst == choices::DstNone) empty = m;
    }
    return empty;
}

void MainPanel::dragLfo (int lfo, juce::Point<float> at)
{
    dragged = lfo;
    draggedTo = at;
    // Held over a page key for a moment: that page, so the effects can be reached too.
    const double now = juce::Time::getMillisecondCounterHiRes();
    int page = -1;
    for (int i : { (int) SynthTab, (int) FxTab })
        if (i != tab && head[(size_t) i]->getBounds().toFloat().contains (at)) page = i;
    if (page < 0) overKey = 0;
    else if (overKey <= 0) overKey = now;
    else if (now - overKey > 350) { overKey = 0; setTab (page); }

    int target = -1;
    auto* under = targetAt (at, target);
    std::vector<LinkLayer::Ring> rings;
    for (const auto& list : targets)
        for (auto* k : list)
            if (k->isActive() && isShown (*k)) rings.push_back ({ middleOf (*k), k->ringRadius(), k == under });
    juce::String label;
    if (under != nullptr)
        label = findConnection (choices::SrcLfo1 + lfo, target) < 0 ? juce::String ("All 12 connections are in use")
                                                                   : "LFO " + juce::String (lfo + 1) + " to " + displayChoices (Mod1_Dst)[target];
    links.toFront (false);
    links.setDrag (std::move (rings), at, label);
}

void MainPanel::dropLfo (int lfo, juce::Point<float> at)
{
    overKey = 0;
    links.endDrag();
    int target = -1;
    if (targetAt (at, target) != nullptr)
        if (const int m = findConnection (choices::SrcLfo1 + lfo, target); m >= 0)
        {
            const int b = Mod1_Src + m * kModSlotParamCount;
            const bool isNew = juce::roundToInt (plainValue (state, b)) == choices::SrcNone;
            // The amount first, so an old one is never heard.
            if (isNew || std::abs (plainValue (state, b + 2)) < 0.005f) setOnce (state, b + 2, 0.3f);
            if (isNew) { setOnce (state, b + 1, (float) target); setOnce (state, b, (float) (choices::SrcLfo1 + lfo)); }
            if (! isLfoOn (lfo)) setOnce (state, Lfo1_On + lfo, 1.0f);
        }
    grips[0]->setVisible (tab == SynthTab);
    grips[1]->setVisible (tab == SynthTab);
    refresh();
}

void MainPanel::refreshLinks()
{
    if (links.isDragging()) dragLfo (dragged, draggedTo);   // also while the mouse rests
    const auto& engine = processor.getEngine();
    const bool sounding = engine.isSounding();
    struct Moved { Knob* knob; int target, count; float low, high, now, off; };   // off: how far LFOs that are off would move it
    std::vector<Moved> moved;
    juce::String note;
    juce::Point<float> noteAt;
    for (int m = 0; m < kNumModSlots; ++m)
    {
        auto& dial = *dials[(size_t) m];
        const int b = Mod1_Src + m * kModSlotParamCount;
        const int src = juce::roundToInt (plainValue (state, b)), dst = juce::roundToInt (plainValue (state, b + 1));
        const int lfo = src - choices::SrcLfo1;
        int side = 2;
        Knob* first = nullptr;
        if (lfo >= 0 && lfo < 2 && dst > choices::DstNone && dst < choices::NumModDests)
            for (auto* k : targets[(size_t) dst])
            {
                if (! isShown (*k)) continue;
                auto it = std::find_if (moved.begin(), moved.end(), [k] (const Moved& x) { return x.knob == k; });
                if (it == moved.end()) it = moved.insert (moved.end(), { k, dst, 0, 0, 0, 0, 0 });
                const float amount = plainValue (state, b + 2), reach = std::abs (amount) * plainValue (state, Lfo1_Depth + lfo * kLfoParamCount);
                if (isLfoOn (lfo))
                {
                    it->low -= reach;
                    it->high += reach;
                    it->now += amount * engine.getLfoValue (lfo);
                }
                else it->off += reach;
                if (first == nullptr) { first = k; side = it->count; }
                ++it->count;
            }
        const bool show = first != nullptr && side < 2;
        if (show)
        {
            const bool small = first->getDiameter() < 60;
            const auto offset = small ? juce::Point<float> (26, 17) : juce::Point<float> (first->ringRadius() + 3, first->ringRadius() - 2);
            dial.place (middleOf (*first).translated (side == 0 ? offset.x : -offset.x, offset.y), small ? 5.5f : 8.0f);
            dial.refresh();
            dial.setOn (isLfoOn (lfo));
            if (dial.isDragged()) { note = dial.amountText(); noteAt = dial.middle().translated (16, -14); }
        }
        dial.setVisible (show || dial.isDragged());
    }
    std::vector<LinkLayer::Arc> arcs;
    for (const auto& k : moved)
    {
        const bool on = k.high > 0 || k.off <= 0;
        const auto at = [&] (float amount) { return movedPosition (state, k.knob->getIndex(), k.target, amount); };
        arcs.push_back ({ middleOf (*k.knob), k.knob->ringRadius() + (k.knob->getDiameter() < 60 ? 0.5f : 2.0f), at (on ? k.low : -k.off), at (on ? k.high : k.off), sounding && on ? at (k.now) : -1.0f, on });
    }
    links.setArcs (std::move (arcs));
    links.setNote (noteAt, note);
}

void MainPanel::openSheet (std::unique_ptr<Sheet> s)
{
    sheet = std::move (s);
    sheet->onClose = [this] { sheet.reset(); };
    addAndMakeVisible (*sheet);
}

void MainPanel::showSave()
{
    auto s = std::make_unique<SaveSheet> (presets);
    auto* raw = s.get();
    openSheet (std::move (s));
    raw->focus();
}

void MainPanel::showAbout() { openSheet (std::make_unique<AboutSheet>()); }

void MainPanel::showScaleMenu()
{
    juce::PopupMenu m;
    const double most = largestScale ? largestScale() : 2.0;
    for (int p : { 75, 100, 125, 150, 175, 200 })
        m.addItem (juce::String (p) + " %", p <= 75 || p / 100.0 <= most + 0.001, std::abs (p / 100.0 - shownScale) < 0.005, [this, p] { if (onScale) onScale (p / 100.0); });
    m.addSeparator();
    m.addItem ("Fit the screen", [this, most] { if (onScale) onScale (most); });
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (scale).withDeletionCheck (*this));
}
} // namespace volt::ui
