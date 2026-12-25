#pragma once

#include "Controls.h"
#include "../PresetManager.h"

namespace volt::ui
{
// What the preset list is narrowed down to. The arrows beside the name step through the same list.
struct PresetFilter
{
    juce::String category, mood, tag, query;
    bool mine = false;                        // only presets saved by the user
    bool favourites = false;                  // only presets with a star
    bool isEmpty() const { return category.isEmpty() && mood.isEmpty() && tag.isEmpty() && query.isEmpty() && ! mine && ! favourites; }
    std::vector<int> apply (const PresetManager&, bool ignoreCategory = false) const;
};

// The display at the top: name, category and mood of the current preset. A click opens the list.
class PresetName final : public juce::Component, public juce::SettableTooltipClient
{
public:
    PresetName (PresetManager&, PresetFilter&);
    std::function<void()> onPress;
    void refresh();
    void step (int delta);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent& e) override { if (const bool s = e.x < kStar; s != overStar) { overStar = s; repaint(); } }
    void mouseEnter (const juce::MouseEvent& e) override { overStar = e.x < kStar; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { overStar = false; repaint(); }
    juce::String getTooltip() override;
private:
    static constexpr int kStar = 40;          // the star is left of this
    bool overStar = false, marked = false;
    PresetManager& presets;
    PresetFilter& filter;
    juce::String name, details;
};

// All presets, over the middle of the window: categories on the left, search, moods and tags above. A click loads a preset
// and leaves the list open, so sounds can be tried one after another.
class Browser final : public juce::Component, private juce::ChangeListener
{
public:
    Browser (PresetManager&, PresetFilter&);
    ~Browser() override;
    std::function<void()> onClose;
    void refresh();                           // follows the current preset
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    int numShown() const { return (int) grid.list.size(); }

private:
    class Categories final : public juce::Component
    {
    public:
        explicit Categories (Browser& b) : owner (b) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent& e) override { if (const int r = e.y / kRow; r != hover) { hover = r; repaint(); } }
        void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
        static constexpr int kRow = 26;
        std::vector<int> counts;              // favourites, all, every category, own presets
    private:
        Browser& owner;
        int hover = -1;
    };
    class Grid final : public juce::Component
    {
    public:
        explicit Grid (Browser& b) : owner (b) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        int cellAt (juce::Point<int>) const;
        static constexpr int kColumns = 4, kRow = 28;
        std::vector<int> list;
        int hover = -1;
        bool overStar = false;
    private:
        static constexpr int kStar = 26;
        bool isStar (juce::Point<int>) const;
        Browser& owner;
    };
    void changeListenerCallback (juce::ChangeBroadcaster*) override { rebuild(); }
    void rebuild();
    void showTags();

    PresetManager& presets;
    PresetFilter& filter;
    juce::TextEditor search;
    std::vector<std::unique_ptr<TextButton>> moods;
    TextButton tag { "All tags", false }, close { "Close" }, rescan { "Look for new files", false };
    Categories categories { *this };
    Grid grid { *this };
    juce::Viewport viewport;
    int current = -2;
};

// Something to fill in or read, in the middle of a darkened window.
class Sheet : public juce::Component
{
public:
    Sheet (const juce::String& title, int width, int height);
    std::function<void()> onClose;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { if (! box.contains (e.getPosition())) done(); }
protected:
    void done();                              // closes the sheet after the current event
    juce::Rectangle<int> box;
private:
    juce::String title;
};

class SaveSheet final : public Sheet
{
public:
    explicit SaveSheet (PresetManager&);
    void paint (juce::Graphics&) override;
    void focus() { name.grabKeyboardFocus(); }
private:
    void save();
    PresetManager& presets;
    juce::TextEditor name, tags, description;
    juce::String categoryName, moodName, error;
    TextButton category { {}, false }, mood { {}, false }, ok { "Save" }, cancel { "Cancel" };
};

class AboutSheet final : public Sheet
{
public:
    AboutSheet();
    void paint (juce::Graphics&) override;
private:
    TextButton ok { "Close" };
};
} // namespace volt::ui
