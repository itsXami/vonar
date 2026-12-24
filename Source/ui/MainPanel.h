#pragma once

#include "../PluginProcessor.h"
#include "Controls.h"
#include "FxRack.h"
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
    Knob* strings[2] {};
    Knob* vowel = nullptr;
    Knob* macros[kNumMacros] {};
    Pick* arpOn = nullptr;
    std::array<std::vector<Knob*>, choices::NumModDests> targets;
};
} // namespace volt::ui
