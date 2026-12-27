#pragma once

#include <juce_events/juce_events.h>

namespace volt
{
// Names of the presets marked with a star, one per line in a text file beside the user's presets, so an update of the plugin
// does not touch them. One list for all open windows (juce::SharedResourcePointer). Message thread only.
class Favourites final : public juce::ChangeBroadcaster
{
public:
    Favourites() : Favourites (defaultFile()) {}
    explicit Favourites (const juce::File& f) : file (f) { load(); }
    static juce::File defaultFile();
    bool contains (const juce::String& name) const { return names.contains (name); }
    bool toggle (const juce::String& name);                    // whether it is a favourite now
    // The size of the window, in a file of its own beside the list: the same for all projects.
    static double loadWindowScale();
    static void saveWindowScale (double);

private:
    void load();
    juce::File file;
    juce::StringArray names;
};
} // namespace volt
