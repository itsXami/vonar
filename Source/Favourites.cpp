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
