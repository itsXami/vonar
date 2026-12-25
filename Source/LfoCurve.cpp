#include "LfoCurve.h"

namespace volt
{
float LfoCurve::bent (float u, float k) noexcept
{
    return std::abs (k) < 0.01f ? u : (std::exp (k * u) - 1.0f) / (std::exp (k) - 1.0f);
}

float LfoCurve::bendThrough (float middle) noexcept
{
    const float m = juce::jlimit (0.001f, 0.999f, middle);
    return juce::jlimit (-kMaxBend, kMaxBend, 2.0f * std::log (1.0f / m - 1.0f));
}

float LfoCurve::valueAt (float x) const noexcept
{
    size_t i = points.size() - 1;
    while (i > 0 && points[i].x > x) --i;
    if (i + 1 >= points.size()) return points.back().y;
    const auto& a = points[i];
    const auto& b = points[i + 1];
    return a.y + (b.y - a.y) * bent (juce::jlimit (0.0f, 1.0f, (x - a.x) / std::max (1.0e-6f, b.x - a.x)), a.bend);
}

int LfoCurve::add (float x, float y)
{
    if ((int) points.size() >= kMaxPoints) return -1;
    x = juce::jlimit (0.0f, 1.0f, x);
    size_t i = 1;
    while (i < points.size() - 1 && points[i].x <= x) ++i;
    auto& before = points[i - 1];
    // Both halves of a bent line keep their part of the bend.
    const float share = (x - before.x) / std::max (1.0e-6f, points[i].x - before.x), bend = before.bend;
    before.bend = bend * share;
    points.insert (points.begin() + (std::ptrdiff_t) i, { x, juce::jlimit (0.0f, 1.0f, y), bend * (1.0f - share) });
    return (int) i;
}

bool LfoCurve::remove (int i)
{
    if (i <= 0 || i >= (int) points.size() - 1) return false;
    points.erase (points.begin() + i);
    return true;
}

void LfoCurve::move (int i, float x, float y)
{
    if (i < 0 || i >= (int) points.size()) return;
    auto& p = points[(size_t) i];
    if (i > 0 && i < (int) points.size() - 1) p.x = juce::jlimit (points[(size_t) i - 1].x, points[(size_t) i + 1].x, x);
    p.y = juce::jlimit (0.0f, 1.0f, y);
}

LfoTable LfoCurve::table() const
{
    LfoTable t;
    for (int i = 0; i < LfoTable::kSize; ++i) t.v[(size_t) i] = 2.0f * valueAt ((float) i / (float) LfoTable::kSize) - 1.0f;
    t.v[LfoTable::kSize] = 2.0f * points.back().y - 1.0f;
    return t;
}

juce::String LfoCurve::toString() const
{
    juce::StringArray all;
    for (const auto& p : points) all.add (juce::String (p.x, 5) + "," + juce::String (p.y, 4) + "," + juce::String (p.bend, 3));
    return all.joinIntoString (";");
}

bool LfoCurve::fromString (const juce::String& s, LfoCurve& out)
{
    std::vector<Point> list;
    for (const auto& part : juce::StringArray::fromTokens (s, ";", ""))
    {
        const auto n = juce::StringArray::fromTokens (part, ",", "");
        if (n.size() != 3 || (int) list.size() >= kMaxPoints) return false;
        for (const auto& number : n)
            if (number.trim().isEmpty() || ! number.trim().containsOnly ("0123456789.-+eE")) return false;
        const Point p { n[0].getFloatValue(), n[1].getFloatValue(), n[2].getFloatValue() };
        if (! (p.x >= 0.0f && p.x <= 1.0f && p.y >= 0.0f && p.y <= 1.0f && std::abs (p.bend) <= kMaxBend + 0.01f)) return false;
        if (! list.empty() && p.x < list.back().x) return false;
        list.push_back (p);
    }
    if (list.size() < 2 || list.front().x > 0.0f || list.back().x < 1.0f) return false;
    out.points = std::move (list);
    return true;
}

const std::vector<LfoCurve::Shape>& LfoCurve::shapes()
{
    constexpr float third = 1.0f / 3.0f;
    static const std::vector<Shape> all {
        { "Fall", { { 0, 1, 0 }, { 1, 0, 0 } } },
        { "Pump", { { 0, 0, -3 }, { 0.625f, 1, 0 }, { 1, 1, 0 } } },
        { "Gate", { { 0, 1, 0 }, { 0.5f, 1, 0 }, { 0.5f, 0, 0 }, { 1, 0, 0 } } },
        { "Triplet", { { 0, 1, -2 }, { third, 0, 0 }, { third, 1, -2 }, { 2 * third, 0, 0 }, { 2 * third, 1, -2 }, { 1, 0, 0 } } },
        { "Stairs", { { 0, 0.25f, 0 }, { 0.25f, 0.25f, 0 }, { 0.25f, 0.5f, 0 }, { 0.5f, 0.5f, 0 }, { 0.5f, 0.75f, 0 }, { 0.75f, 0.75f, 0 }, { 0.75f, 1, 0 }, { 1, 1, 0 } } },
        { "Swell", { { 0, 0, 2 }, { 0.5f, 1, -2 }, { 1, 0, 0 } } } };
    return all;
}
} // namespace volt
