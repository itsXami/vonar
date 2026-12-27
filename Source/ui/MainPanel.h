#pragma once

#include "../PluginProcessor.h"
#include "Controls.h"
#include "FxRack.h"
#include "LfoEditor.h"
#include "ModLinks.h"
#include "Presets.h"
#include "Views.h"

namespace volt::ui
{
// The controls of one page, with the titles printed beside them.
class Page final : public juce::Component
{
public:
    Page() { setInterceptsMouseClicks (false, true); }
    void paint (juce::Graphics&) override;
    struct Title { juce::Point<int> at; juce::String text; };   // at: left end of the baseline
    std::vector<Title> titles;
    std::vector<std::unique_ptr<juce::Component>> owned;
    std::vector<ParamControl*> controls;                        // refreshed while the page is shown
    std::vector<SwitchKey*> switches;
};

// One of the twelve modulation connections: what moves, what it moves, and how much.
class Connection final : public juce::Component
{
public:
    Connection (State&, int slot);
    void refresh();
    void paint (juce::Graphics&) override;
private:
    State& state;
    int slot, first, source = -1, target = -1;
    bool live = true;                         // its LFO is on
    Pick from, to;
    AmountSlider amount;
};

// 1240 x 800 units: the head with the preset display and the page keys, the chosen page, and the macros with the output, which
// are always there. The editor scales the whole panel.
class MainPanel final : public juce::Component
{
public:
    static constexpr int kWidth = place::kWidth, kHeight = place::kHeight;
    enum Tab { SynthTab, ModTab, FxTab };

    explicit MainPanel (VoltAudioProcessor&);
    ~MainPanel() override;
    void paint (juce::Graphics&) override;
    void refresh();                           // called by the editor 30 times a second
    void setTab (int tab);
    int getTab() const noexcept { return tab; }
    void setEnvelope (int env);
    FxRack* getFxRack() noexcept { return &rack; }
    void showBrowser (bool);
    Browser* getBrowser() noexcept { return browser.get(); }
    void showSave();
    void showAbout();
    void showLfo (int lfo);                   // the drawing over the middle of the window; -1 closes it
    LfoEditor* getLfoEditor() noexcept { return lfoEditor.get(); }
    // Dragging an LFO onto a knob: the target under `at`, or -1; and what happens when it is dropped there.
    Knob* targetAt (juce::Point<float> at, int& target) const;
    void dragLfo (int lfo, juce::Point<float> at);
    void dropLfo (int lfo, juce::Point<float> at);
    bool isOscOn (int osc) const { return plainValue (state, OscA_On + osc) >= 0.5f && isOscHeard (osc); }
    void switchOsc (int osc);                 // what its On/Off button does
    AmountDial& getDial (int slot) { return *dials[(size_t) slot]; }

    std::function<void (double)> onScale;     // the size was chosen from the menu
    std::function<double()> largestScale;     // that fits on the screen
    double shownScale = 1.0;

private:
    template <typename T, typename... Args> T& add (Page&, Args&&...);
    Knob& knob (Page&, int param, const juce::String& caption, juce::Point<int> centre, int diameter, int width, int target = -1);
    void buildSynth();
    void buildMod();
    void buildRow();
    void openSheet (std::unique_ptr<Sheet>);
    void showScaleMenu();
    bool isShown (const Knob&) const;
    juce::Point<float> middleOf (const Knob&) const;
    int findConnection (int source, int target) const;     // its slot, or a free one, or -1
    void refreshLinks();
    void addLfo (Page&, int lfo, juce::Point<int> title, Knob& depth, Pick& shape);   // its title and what turns grey while it is off
    bool isOscHeard (int osc) const;                       // its level, or what it does to the other oscillator, is above nothing
    bool isLfoOn (int lfo) const { return plainValue (state, Lfo1_On + lfo) >= 0.5f; }

    VoltAudioProcessor& processor;
    State& state;
    PresetManager& presets;
    juce::SharedResourcePointer<Skin> skin;
    PresetFilter filter;
    Page synth, mod, row;
    FxRack rack;
    int tab = SynthTab, envelope = 0;

    PresetName name { presets, filter };
    Key previous { "Previous preset", place::previous, Key::Previous }, next { "Next preset", place::next, Key::Next };
    std::vector<std::unique_ptr<Key>> head, envelopeKeys;
    TextButton scale { "100 %", false };
    class Logo;
    std::unique_ptr<Logo> logo;
    std::unique_ptr<Browser> browser;
    std::unique_ptr<Sheet> sheet;
    std::unique_ptr<LfoEditor> lfoEditor;
    std::array<CurveHistory, 2> drawings;
    LinkLayer links;
    std::vector<std::unique_ptr<LfoGrip>> grips;
    std::vector<std::unique_ptr<AmountDial>> dials;        // one per connection
    double overKey = 0;                       // since when an LFO is held over the key of another page
    int dragged = 0;
    juce::Point<float> draggedTo;

    std::vector<WavetableView*> tables;
    std::vector<LfoView*> lfos[2];            // by page
    std::vector<EnvelopeView*> envelopes;
    std::vector<Connection*> connections;
    FilterResponseView* response = nullptr;
    EnvelopeView* shownEnvelope = nullptr;
    ScopeView* scope = nullptr;
    LevelMeter* meter = nullptr;
    Fader* faders[4] {};
    Knob* rates[2][2] {};                     // page, LFO: a rate in Hz or a note length
    struct LfoParts { TextButton* onOff; Knob* depth; Pick* shape; juce::Colour colour; std::vector<SwitchKey*> keys; };
    LfoParts lfoParts[2][2] {};               // page, LFO
    struct OscParts { TextButton* onOff; Knob* level; Pick* table; SwitchKey* string; std::vector<Knob*> knobs; };   // knobs: all but the level
    OscParts oscParts[2] {};
    Knob* strings[2] {};
    Knob* vowel = nullptr;
    Knob* macros[kNumMacros] {};
    Pick* arpOn = nullptr;
    std::array<std::vector<Knob*>, choices::NumModDests> targets;
};
} // namespace volt::ui
