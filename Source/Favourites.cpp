#include "Favourites.h"
#include "PresetManager.h"

namespace volt
{
juce::File Favourites::defaultFile() { return PresetManager::getUserPresetDirectory().getSiblingFile ("Favourites.txt"); }

void Favourites::load()
{
    if (! file.existsAsFile()) return;
    names = juce::StringArray::fromLines (file.loadFileAsString());
    names.trim();
    names.removeEmptyStrings();
    names.removeDuplicates (false);
}

static juce::File sizeFile() { return Favourites::defaultFile().getSiblingFile ("Window size.txt"); }

double Favourites::loadWindowScale()
{
    const double percent = sizeFile().loadFileAsString().getDoubleValue();
    return percent > 0.0 ? percent * 0.01 : 1.0;
}

void Favourites::saveWindowScale (double s)
{
    sizeFile().getParentDirectory().createDirectory();
    sizeFile().replaceWithText (juce::String (juce::roundToInt (s * 100.0)));
}

bool Favourites::toggle (const juce::String& name)
{
    load();   // another program may have changed the file
    const bool add = ! names.contains (name);
    if (add) names.add (name); else names.removeString (name);
    file.getParentDirectory().createDirectory();
    file.replaceWithText (names.joinIntoString ("\n") + "\n");
    sendChangeMessage();
    return add;
}
} // namespace volt
