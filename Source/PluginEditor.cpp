#include "PluginEditor.h"

using Panel = volt::ui::MainPanel;

VoltAudioProcessorEditor::VoltAudioProcessorEditor (VoltAudioProcessor& p) : AudioProcessorEditor (p), proc (p), panel (p)
{
    setLookAndFeel (&look);
    tooltips.setLookAndFeel (&look);
    addAndMakeVisible (panel);
    setResizable (true, true);
    panel.onScale = [this] (double s) { applyScale (s); };
    panel.largestScale = [this] { return largestScale(); };
    applyScale (std::min (juce::jlimit (0.75, 2.0, (double) proc.getUiScale()), largestScale()));
    openedScale = panel.shownScale;
    startTimerHz (30);
}

void VoltAudioProcessorEditor::applyScale (double s)
{
    setResizeLimits (Panel::kWidth * 3 / 4, Panel::kHeight * 3 / 4, Panel::kWidth * 2, Panel::kHeight * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) Panel::kWidth / Panel::kHeight);
    setSize (juce::roundToInt (Panel::kWidth * s), juce::roundToInt (Panel::kHeight * s));
}

VoltAudioProcessorEditor::~VoltAudioProcessorEditor()
{
    stopTimer();
    // Only a size that was chosen by hand is remembered, not one that was reduced to fit this screen.
    if (std::abs (panel.shownScale - openedScale) > 0.005) proc.setUiScale ((float) panel.shownScale);
    tooltips.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

double VoltAudioProcessorEditor::largestScale() const
{
    const auto& displays = juce::Desktop::getInstance().getDisplays();
    const auto* peer = getPeer();
    const auto* display = peer != nullptr ? displays.getDisplayForRect (getScreenBounds()) : displays.getDisplayForPoint (juce::Desktop::getMousePosition().toFloat());
    if (display == nullptr) display = displays.getPrimaryDisplay();
    if (display == nullptr) return 1.0;
    // In real pixels, because a host may scale the window itself. Before the window opens, the scale of the display is the best guess.
    const double pixels = peer != nullptr ? juce::Component::getApproximateScaleFactorForComponent (this) * peer->getPlatformScaleFactor() : display->scale;
    const auto area = display->userBounds.toDouble() * display->scale;
    // Room for the frame that the host draws around the window.
    const double frame = 70.0 * display->scale, side = 24.0 * display->scale;
    return juce::jlimit (0.75, 2.0, std::min ((area.getWidth() - side) / (Panel::kWidth * pixels), (area.getHeight() - frame) / (Panel::kHeight * pixels)));
}

void VoltAudioProcessorEditor::resized()
{
    const double s = std::min ((double) getWidth() / Panel::kWidth, (double) getHeight() / Panel::kHeight);
    panel.setTransform (juce::AffineTransform::scale ((float) s));
    panel.shownScale = s;
}
