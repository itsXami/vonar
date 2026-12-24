#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace volt::ui
{
// Once no text field is in use, the keyboard goes back to the host, so that it can play notes with the computer keyboard.
void returnKeyboardToHost (juce::Component& window);
}
