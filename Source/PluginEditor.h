#pragma once

#include "ui/MainPanel.h"
#include "ui/HostFocus.h"

// The window: scales the main panel and drives it with a timer.
class VoltAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VoltAudioProcessorEditor (VoltAudioProcessor&);
    ~VoltAudioProcessorEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (volt::ui::colours::window); }
    void resized() override;
    volt::ui::MainPanel& getPanel() noexcept { return panel; }

private:
    void timerCallback() override { panel.refresh(); volt::ui::returnKeyboardToHost (*this); }
    double largestScale() const;
    void applyScale (double);

    VoltAudioProcessor& proc;
    volt::ui::LookAndFeel look;
    volt::ui::MainPanel panel;
    juce::TooltipWindow tooltips { this, 700 };
    double openedScale = 1.0;           // the last size that was not chosen by hand
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoltAudioProcessorEditor)
};
