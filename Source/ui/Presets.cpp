#include "Presets.h"

namespace volt::ui
{
using J = juce::Justification;

std::vector<int> PresetFilter::apply (const PresetManager& presets, bool ignoreCategory) const
{
    std::vector<int> out;
    const auto q = query.trim().toLowerCase();
    const auto& all = presets.getPresets();
    for (size_t i = 0; i < all.size(); ++i)
    {
        const auto& p = all[i];
        if (! ignoreCategory && ((category.isNotEmpty() && p.category != category) || (mine && p.isFactory))) continue;
        if (tag.isNotEmpty() && ! p.tags.contains (tag)) continue;
        if (mood.isNotEmpty() && p.mood != mood) continue;
        if (q.isNotEmpty() && ! (p.name + " " + p.tags.joinIntoString (" ") + " " + p.description + " " + p.category + " " + p.mood).toLowerCase().contains (q)) continue;
        out.push_back ((int) i);
    }
    return out;
}

// ---------------------------------------------------------------------------------------------- name display
PresetName::PresetName (PresetManager& p, PresetFilter& f) : presets (p), filter (f)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTitle ("Presets");
    refresh();
}

void PresetName::refresh()
{
    const auto n = presets.getCurrentPresetName();
    const int i = presets.getCurrentIndex();
    juce::String d;
    if (i >= 0)
    {
        const auto& p = presets.getPresets()[(size_t) i];
        d = p.category + (p.mood.isNotEmpty() ? "   " + p.mood.toLowerCase() : juce::String());
    }
    if (n == name && d == details) return;
    name = n;
    details = d;
    const auto about = i >= 0 ? presets.getPresets()[(size_t) i].description : juce::String();
    setTooltip (about.isNotEmpty() ? about : juce::String ("Browse presets"));
    repaint();
}

void PresetName::step (int delta)
{
    const auto list = filter.apply (presets);
    if (list.empty()) return;
    const int n = (int) list.size();
    const auto it = std::find (list.begin(), list.end(), presets.getCurrentIndex());
    const int at = it == list.end() ? (delta > 0 ? 0 : n - 1) : ((int) (it - list.begin()) + delta + n) % n;
    presets.loadPreset (list[(size_t) at]);
    refresh();
}

void PresetName::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (16, 0);
    chevron (g, { r.getRight() - 5, r.getCentreY() + 1 }, isMouseOver() ? colours::text : colours::dim);
    r.removeFromRight (24);
    const float w = textWidth (details, 14.5f) + 4;
    text (g, details, r.removeFromRight (w), colours::dim, J::centredRight, 14.5f);
    text (g, name, r, isMouseOver() ? juce::Colours::white : colours::text, J::centredLeft, 20, true);
}

// ---------------------------------------------------------------------------------------------- list
static void setUpField (juce::TextEditor& e, const juce::String& hint)
{
    e.setFont (font (14.5f));
    e.setTextToShowWhenEmpty (hint, colours::dim);
    e.setIndents (10, 0);
    e.setJustification (J::centredLeft);
    e.setBorder ({ 0, 0, 0, 0 });
}

Browser::Browser (PresetManager& p, PresetFilter& f) : presets (p), filter (f)
{
    setBounds (36, 76, 1168, 516);
    // The field takes the keyboard only when it is clicked, so the keys of the host keep working.
    setUpField (search, "Search");
    search.setText (filter.query, false);
    search.setSelectAllWhenFocused (true);
    search.setWantsKeyboardFocus (false);
    search.addMouseListener (this, false);
    search.onFocusLost = [this] { search.setWantsKeyboardFocus (false); };
    search.onTextChange = [this] { filter.query = search.getText(); rebuild(); };
    search.onReturnKey = [] { juce::Component::unfocusAllComponents(); };
    search.onEscapeKey = [this] { if (search.isEmpty()) juce::Component::unfocusAllComponents(); else search.setText ({}); };
    addAndMakeVisible (search);
    search.setBounds (16, 14, 180, 30);

    int x = 212;
    auto names = PresetManager::moods();
    names.insert (0, "All moods");
    for (int i = 0; i < names.size(); ++i)
    {
        auto b = std::make_unique<TextButton> (names[i]);
        const auto mood = i == 0 ? juce::String() : names[i];
        b->onPress = [this, mood] { filter.mood = mood; rebuild(); };
        const int w = juce::roundToInt (textWidth (names[i], 14, true)) + 26;
        b->setBounds (x, 14, w, 30);
        x += w + 6;
        addAndMakeVisible (*b);
        moods.push_back (std::move (b));
    }
    tag.setMenu (colours::text, 14.5f);
    tag.setBounds (x + 14, 14, 190, 30);
    tag.onPress = [this] { showTags(); };
    addAndMakeVisible (tag);
    close.setBounds (getWidth() - 16 - 76, 14, 76, 30);
    close.onPress = [this] { if (onClose) onClose(); };
    addAndMakeVisible (close);
    rescan.setBounds (26, getHeight() - 38, juce::roundToInt (textWidth ("Look for new files", 14)) + 2, 26);
    rescan.setTooltip ("Reads the folder with your own presets again: " + PresetManager::getUserPresetDirectory().getFullPathName());
    rescan.onPress = [this] { presets.rescan(); };
    addAndMakeVisible (rescan);

    categories.setBounds (16, 58, 180, Categories::kRow * (PresetManager::categories().size() + 2));
    addAndMakeVisible (categories);
    viewport.setViewedComponent (&grid, false);
    viewport.setScrollBarsShown (true, false);
    viewport.setBounds (212, 58, getWidth() - 212 - 8, getHeight() - 58 - 44);
    addAndMakeVisible (viewport);
    presets.addChangeListener (this);
    rebuild();
    refresh();
}

Browser::~Browser() { presets.removeChangeListener (this); }

void Browser::mouseDown (const juce::MouseEvent& e)
{
    if (e.eventComponent != &search) { juce::Component::unfocusAllComponents(); return; }
    search.setWantsKeyboardFocus (true);
    search.grabKeyboardFocus();
}

void Browser::rebuild()
{
    grid.list = filter.apply (presets);
    grid.hover = -1;
    const auto names = PresetManager::categories();
    categories.counts.assign ((size_t) names.size() + 2, 0);
    for (int i : filter.apply (presets, true))
    {
        const auto& p = presets.getPresets()[(size_t) i];
        ++categories.counts[0];
        if (const int c = names.indexOf (p.category); c >= 0) ++categories.counts[(size_t) c + 1];
        if (! p.isFactory) ++categories.counts.back();
    }
    for (size_t i = 0; i < moods.size(); ++i) moods[i]->setOn (i == 0 ? filter.mood.isEmpty() : filter.mood == PresetManager::moods()[(int) i - 1]);
    tag.setLabel (filter.tag.isEmpty() ? juce::String ("All tags") : filter.tag);
    const int rows = ((int) grid.list.size() + Grid::kColumns - 1) / Grid::kColumns;
    grid.setSize (viewport.getWidth() - 12, std::max (viewport.getHeight(), rows * Grid::kRow));
    viewport.setViewPosition (0, 0);
    current = -2;
    refresh();
    repaint();
}

void Browser::refresh()
{
    const int now = presets.getCurrentIndex();
    if (now == current) return;
    current = now;
    const auto it = std::find (grid.list.begin(), grid.list.end(), now);
    if (it != grid.list.end() && grid.hover < 0)   // keep it in view while stepping with the arrows
    {
        const int y = (int) (it - grid.list.begin()) / Grid::kColumns * Grid::kRow, top = viewport.getViewPositionY();
        if (y < top || y + Grid::kRow > top + viewport.getHeight()) viewport.setViewPosition (0, std::max (0, y - viewport.getHeight() / 2));
    }
    repaint();
}

void Browser::showTags()
{
    juce::StringArray all;
    for (const auto& p : presets.getPresets())
        for (const auto& t : p.tags) all.addIfNotAlreadyThere (t);
    all.sortNatural();
    juce::PopupMenu m;
    m.addItem ("All tags", true, filter.tag.isEmpty(), [this] { filter.tag = {}; rebuild(); });
    m.addSeparator();
    for (const auto& t : all) m.addItem (t, true, t == filter.tag, [this, t] { filter.tag = t; rebuild(); });
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (tag).withDeletionCheck (*this));
}

void Browser::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (colours::sheet);
    g.fillRoundedRectangle (r, 5);
    g.setColour (colours::edge);
    g.drawRoundedRectangle (r.reduced (0.5f), 5, 1);
    const int shown = grid.hover >= 0 ? grid.hover : current;
    const juce::Rectangle<float> foot (222, r.getBottom() - 38, r.getWidth() - 240, 26);
    if (grid.list.empty()) text (g, "Nothing matches. Try another mood, tag or word.", { 222, 70, 600, 26 }, colours::dim, J::centredLeft, 15);
    if (shown >= 0 && shown < (int) presets.getPresets().size())
        text (g, presets.getPresets()[(size_t) shown].description, foot, colours::dim, J::centredLeft, 14);
}

void Browser::Categories::paint (juce::Graphics& g)
{
    auto names = PresetManager::categories();
    names.insert (0, "All sounds");
    names.add ("My presets");
    for (int i = 0; i < names.size(); ++i)
    {
        const juce::Rectangle<float> r (0, (float) (i * kRow), (float) getWidth(), (float) kRow - 1);
        const bool on = i == 0 ? owner.filter.category.isEmpty() && ! owner.filter.mine : i == names.size() - 1 ? owner.filter.mine : owner.filter.category == names[i];
        if (on || i == hover)
        {
            g.setColour (on ? colours::raised : colours::button);
            g.fillRoundedRectangle (r, 3);
        }
        const int n = i < (int) counts.size() ? counts[(size_t) i] : 0;
        text (g, names[i], r.reduced (10, 0), n == 0 && ! on ? colours::faint : colours::text, J::centredLeft, 14.5f, on);
        text (g, juce::String (n), r.reduced (10, 0), colours::dim, J::centredRight, 13);
    }
}

void Browser::Categories::mouseDown (const juce::MouseEvent& e)
{
    const auto names = PresetManager::categories();
    const int i = e.y / kRow;
    if (i < 0 || i > names.size() + 1) return;
    owner.filter.mine = i == names.size() + 1;
    owner.filter.category = i == 0 || owner.filter.mine ? juce::String() : names[i - 1];
    juce::Component::unfocusAllComponents();
    owner.rebuild();
}

int Browser::Grid::cellAt (juce::Point<int> p) const
{
    const int i = p.y / kRow * kColumns + juce::jlimit (0, kColumns - 1, p.x * kColumns / std::max (1, getWidth()));
    return p.y >= 0 && i < (int) list.size() ? list[(size_t) i] : -1;
}

void Browser::Grid::paint (juce::Graphics& g)
{
    const auto clip = g.getClipBounds();
    const float w = (float) getWidth() / (float) kColumns;
    for (int row = clip.getY() / kRow; row <= clip.getBottom() / kRow; ++row)
        for (int c = 0; c < kColumns; ++c)
        {
            const int i = row * kColumns + c;
            if (i >= (int) list.size()) return;
            const auto& p = owner.presets.getPresets()[(size_t) list[(size_t) i]];
            const bool on = list[(size_t) i] == owner.current, over = list[(size_t) i] == hover;
            const juce::Rectangle<float> r ((float) c * w, (float) (row * kRow), w - 6, (float) kRow - 2);
            if (on || over)
            {
                g.setColour (on ? colours::ink : colours::button);
                g.fillRoundedRectangle (r, 3);
            }
            auto t = r.reduced (10, 0);
            if (owner.filter.category.isEmpty())
                text (g, p.category, t.removeFromRight (textWidth (p.category, 12) + 6), on ? juce::Colour (0xff4a4e4e) : colours::faint, J::centredRight, 12);
            text (g, p.name, t, on ? juce::Colour (0xff0c0d0e) : colours::text, J::centredLeft, 14.5f, on);
        }
}

void Browser::Grid::mouseDown (const juce::MouseEvent& e)
{
    juce::Component::unfocusAllComponents();
    if (const int i = cellAt (e.getPosition()); i >= 0 && ! e.mods.isPopupMenu())
    {
        owner.presets.loadPreset (i);
        owner.refresh();
    }
}

void Browser::Grid::mouseMove (const juce::MouseEvent& e) { if (const int i = cellAt (e.getPosition()); i != hover) { hover = i; owner.repaint(); } }
void Browser::Grid::mouseExit (const juce::MouseEvent&) { hover = -1; owner.repaint(); }

// ---------------------------------------------------------------------------------------------- sheets
Sheet::Sheet (const juce::String& t, int w, int h) : title (t)
{
    setBounds (0, 0, place::kWidth, place::kHeight);
    box = getLocalBounds().withSizeKeepingCentre (w, h);
}

void Sheet::done()
{
    juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<Sheet> (this)] {
        if (safe == nullptr) return;
        juce::Component::unfocusAllComponents();
        if (safe->onClose) safe->onClose();
    });
}

void Sheet::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.6f));
    g.setColour (colours::sheet);
    g.fillRoundedRectangle (box.toFloat(), 5);
    g.setColour (colours::edge);
    g.drawRoundedRectangle (box.toFloat().reduced (0.5f), 5, 1);
    text (g, title, box.toFloat().reduced (24, 18).withHeight (28), colours::text, J::centredLeft, 20, true);
}

SaveSheet::SaveSheet (PresetManager& p) : Sheet ("Save preset", 520, 372), presets (p)
{
    const int i = presets.getCurrentIndex();
    const auto now = presets.getCurrentPresetName();
    categoryName = i >= 0 ? presets.getPresets()[(size_t) i].category : juce::String ("Lead");
    moodName = i >= 0 && presets.getPresets()[(size_t) i].mood.isNotEmpty() ? presets.getPresets()[(size_t) i].mood : juce::String ("Medium");
    setUpField (name, {});
    setUpField (tags, "User");
    setUpField (description, "One sentence");
    name.setText (now == "Init" ? juce::String ("My Preset") : now, false);
    name.setSelectAllWhenFocused (true);
    const int x = box.getX() + 124, w = box.getWidth() - 124 - 24;
    int y = box.getY() + 62;
    for (juce::Component* c : { (juce::Component*) &name, (juce::Component*) &category, (juce::Component*) &mood, (juce::Component*) &tags, (juce::Component*) &description })
    {
        c->setBounds (x, y, w, 32);
        addAndMakeVisible (*c);
        y += 42;
    }
    for (auto* e : { &name, &tags, &description })
    {
        e->onReturnKey = [this] { save(); };
        e->onEscapeKey = [this] { done(); };
    }
    const auto list = [this] (TextButton& b, juce::String& value, const juce::StringArray& items) {
        b.setMenu (colours::text, 14.5f);
        b.setLabel (value);
        b.onPress = [this, &b, &value, items] {
            juce::PopupMenu m;
            for (const auto& s : items) m.addItem (s, true, s == value, [&b, &value, s] { value = s; b.setLabel (s); });
            m.setLookAndFeel (&getLookAndFeel());
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (b).withDeletionCheck (*this));
        };
    };
    list (category, categoryName, PresetManager::categories());
    list (mood, moodName, PresetManager::moods());
    ok.setOn (true);
    ok.setBounds (box.getRight() - 24 - 96, box.getBottom() - 24 - 34, 96, 34);
    cancel.setBounds (ok.getX() - 8 - 96, ok.getY(), 96, 34);
    ok.onPress = [this] { save(); };
    cancel.onPress = [this] { done(); };
    addAndMakeVisible (ok);
    addAndMakeVisible (cancel);
}

void SaveSheet::save()
{
    juce::StringArray t;
    t.addTokens (tags.isEmpty() ? juce::String ("User") : tags.getText(), ",", "\"");
    t.trim();
    t.removeEmptyStrings();
    error = presets.saveUserPreset (name.getText(), categoryName, t, description.getText(), moodName);
    if (error.isEmpty()) done(); else repaint();
}

void SaveSheet::paint (juce::Graphics& g)
{
    Sheet::paint (g);
    int y = box.getY() + 62;
    for (const char* s : { "Name", "Category", "Mood", "Tags", "Description" })
    {
        text (g, s, juce::Rectangle<int> (box.getX() + 24, y, 96, 32).toFloat(), colours::dim, J::centredLeft, 14.5f);
        y += 42;
    }
    if (error.isNotEmpty()) text (g, error, juce::Rectangle<int> (box.getX() + 24, ok.getY(), cancel.getX() - box.getX() - 36, 34).toFloat(), colours::filter, J::centredLeft, 13.5f);
}

AboutSheet::AboutSheet() : Sheet ({}, 600, 336)
{
    ok.setBounds (box.getRight() - 24 - 96, box.getBottom() - 24 - 34, 96, 34);
    ok.onPress = [this] { done(); };
    addAndMakeVisible (ok);
}

void AboutSheet::paint (juce::Graphics& g)
{
    Sheet::paint (g);
    auto r = box.toFloat().reduced (28, 28);
    drawLogo (g, r.getPosition(), 26, colours::ink, colours::macro);
    text (g, VOLT_VERSION_STRING, r.withHeight (26), colours::dim, J::centredRight, 15);
    r.removeFromTop (48);
    g.setColour (colours::text);
    g.setFont (font (14.5f));
    g.drawMultiLineText ("Wavetable synthesizer by Xami.\n\n"
                         "Free software under the GNU Affero General Public License, version 3. You may use, study, share and change it under that "
                         "licence; it comes with no warranty. The name and logo are not covered by the licence.\n\n"
                         "Built with JUCE (AGPLv3). Interface typeface: Barlow (SIL Open Font License 1.1).\n"
                         "Made with the help of Claude (AI assistant).",
                         juce::roundToInt (r.getX()), juce::roundToInt (r.getY()) + 12, juce::roundToInt (r.getWidth()), J::left, 4.0f);
}
} // namespace volt::ui
