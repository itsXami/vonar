#include "HostFocus.h"

#if JUCE_WINDOWS
 #include <windows.h>
#endif

namespace volt::ui
{
void returnKeyboardToHost ([[maybe_unused]] juce::Component& window)
{
   #if JUCE_WINDOWS
    if (juce::Component::getCurrentlyFocusedComponent() != nullptr || juce::ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown()) return;
    if (const auto* peer = window.getPeer())
        if (auto* own = (HWND) peer->getNativeHandle(); GetFocus() == own)
            if (auto* host = GetAncestor (own, GA_PARENT); host != nullptr && host != GetDesktopWindow()) SetFocus (host);
   #endif
}
} // namespace volt::ui
