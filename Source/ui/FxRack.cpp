#include "FxRack.h"
#include "../PresetManager.h"
#include "../dsp/Effects.h"

#include <complex>

namespace volt::ui
{
namespace
{
using cf = std::complex<float>;
constexpr float kPi = juce::MathConstants<float>::pi;

bool isOnParam (juce::AudioProcessorValueTreeState& state, int effect)
{
    return state.getRawParameterValue (spec (fx::onParam (effect)).id)->load() >= 0.5f;
}

std::vector<int> watchedParams (int effect)
{
    switch (effect)
    {
        case fx::Distortion: return { DistType, DistDrive, DistTone, DistMix, DistKeepLow };
        case fx::Chorus:     return { ChoRate, ChoDepth, ChoMix };
        case fx::Phaser:     return { PhaRate, PhaDepth, PhaMix };
        case fx::Flanger:    return { FlaRate, FlaDepth, FlaMix };
        case fx::Filter:     return { FxfType, FxfCutoff, FxfRes, FxfMix };
        case fx::Eq:         return { EqLowFreq, EqLowGain, EqMidFreq, EqMidGain, EqMidQ, EqHighFreq, EqHighGain };
        case fx::Pump:       return { PumpAmount, PumpRate };
        case fx::Delay:      return { DlyMode, DlyTime, DlyFeedback, DlyMix };
        case fx::Reverb:     return { RevSize, RevDamp, RevMix, RevLowCut, RevHighCut };
        case fx::Compressor: return { Squash, CompThreshold, CompRatio, CompGain };
        default:             return {};
    }
}

// Frequency graphs share one axis and dB range per effect.
bool isFrequencyGraph (int e) { return e == fx::Filter || e == fx::Eq || e == fx::Reverb || e == fx::Phaser || e == fx::Flanger; }
void dbRange (int e, float& lo, float& hi)
{
    if (e == fx::Eq) { lo = -18.0f; hi = 18.0f; }
    else if (e == fx::Filter) { lo = -30.0f; hi = 18.0f; }
    else { lo = -30.0f; hi = 6.0f; }
}

juce::String hzText (float hz) { return hz >= 1000.0f ? juce::String (hz / 1000.0f, hz >= 10000.0f ? 1 : 2) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz"; }
juce::String dbText (float db) { return (db > 0.05f ? "+" : "") + juce::String (db, 1) + " dB"; }
} // namespace

juce::Colour fxColour (int effect)
{
    static const juce::uint32 c[fx::NumEffects] = { 0xffff9646, 0xff4ad6be, 0xff6ebaf0, 0xffc79cf5, 0xff8cd660,
                                                    0xffe8ece8, 0xfff6c448, 0xff6ebaf0, 0xffaa96ff, 0xffff8a7a };
    return juce::Colour (c[juce::jlimit (0, fx::NumEffects - 1, effect)]);
}

// =================================================================================================
FxGraph::FxGraph (juce::AudioProcessorValueTreeState& s, int e, bool isMini) : state (s), effect (e), mini (isMini)
{
    watched = watchedParams (effect);
    watched.push_back (fx::onParam (effect));
    lastValues.assign (watched.size(), -1.0e9f);
    setInterceptsMouseClicks (! mini, false);
}

float FxGraph::get (int p) const { return state.getRawParameterValue (spec (p).id)->load(); }

void FxGraph::setParam (int p, float v)
{
    if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (state.getParameter (spec (p).id)))
        r->setValueNotifyingHost (r->convertTo0to1 (juce::jlimit (spec (p).minValue, spec (p).maxValue, v)));
}

void FxGraph::refresh()
{
    bool changed = false;
    for (size_t i = 0; i < watched.size(); ++i)
    {
        const float v = get (watched[i]);
        if (std::abs (v - lastValues[i]) > 1.0e-6f)
        {
            lastValues[i] = v;
            changed = true;
        }
    }
    if (changed)
        repaint();
}

juce::Rectangle<float> FxGraph::plotArea() const
{
    return mini ? getLocalBounds().toFloat().reduced (1.0f, 2.0f) : getLocalBounds().toFloat().reduced (8.0f, 8.0f);
}

float FxGraph::xOfHz (float hz) const
{
    const auto a = plotArea();
    return a.getX() + a.getWidth() * std::log (juce::jlimit (20.0f, 20000.0f, hz) / 20.0f) / std::log (1000.0f);
}

float FxGraph::hzOfX (float x) const
{
    const auto a = plotArea();
    return 20.0f * std::pow (1000.0f, juce::jlimit (0.0f, 1.0f, (x - a.getX()) / a.getWidth()));
}

// The shape every graph draws, as y in 0 (top) .. 1 (bottom) for x in 0 .. 1.
juce::Path FxGraph::curvePath() const
{
    const auto a = plotArea();
    const int pts = mini ? 48 : 160;
    float lo = 0.0f, hi = 0.0f;
    dbRange (effect, lo, hi);
    auto yOfDb = [&] (float db) { return (hi - juce::jlimit (lo, hi, db)) / (hi - lo); };

    FxParams eqp;
    if (effect == fx::Eq)
    {
        eqp.eqLowFreq = get (EqLowFreq); eqp.eqLowGain = get (EqLowGain);
        eqp.eqMidFreq = get (EqMidFreq); eqp.eqMidGain = get (EqMidGain); eqp.eqMidQ = get (EqMidQ);
        eqp.eqHighFreq = get (EqHighFreq); eqp.eqHighGain = get (EqHighGain);
    }

    juce::Path path;
    for (int i = 0; i <= pts; ++i)
    {
        const float x = (float) i / (float) pts;
        const float hz = 20.0f * std::pow (1000.0f, x);
        float y = 0.5f;
        switch (effect)
        {
            case fx::Distortion:
            {
                const float t = x * 2.0f - 1.0f, drive = get (DistDrive), mix = get (DistMix);
                const float g = 1.0f + drive * 12.0f;
                float f;
                switch (juce::roundToInt (get (DistType)))
                {
                    case choices::Tube:     f = (std::tanh (g * t + 0.35f) - std::tanh (0.35f)) / (1.0f + std::tanh (0.35f)); break;
                    case choices::Hard:     f = juce::jlimit (-1.0f, 1.0f, g * t * 0.6f); break;
                    case choices::Fold:     f = std::sin (g * t * kPi * 0.25f); break;
                    case choices::Bitcrush: { const float lv = 2.0f + (1.0f - drive) * 14.0f; f = std::round (t * lv) / lv; break; }
                    case choices::Soft:
                    default:                f = std::tanh (g * t) / std::tanh (g); break;
                }
                y = 0.5f - 0.45f * (t + mix * (f - t));
                break;
            }
            case fx::Chorus:
            {
                const float cycles = juce::jlimit (0.5f, 8.0f, get (ChoRate) * 2.0f);
                y = 0.5f - 0.4f * juce::jmax (0.05f, get (ChoDepth)) * std::sin (2.0f * kPi * x * cycles);
                break;
            }
            case fx::Phaser:
            {
                const float depth = get (PhaDepth), m = get (PhaMix);
                const float fc = 180.0f * std::exp2 ((1.0f + 5.0f * depth) * 0.5f);
                const float phi = -2.0f * std::atan (hz / fc);
                const cf h = (1.0f - 0.5f * m) + 0.5f * m * std::polar (1.0f, 6.0f * phi);
                y = yOfDb (juce::Decibels::gainToDecibels (std::abs (h), -60.0f));
                break;
            }
            case fx::Flanger:
            {
                const float depth = get (FlaDepth), m = get (FlaMix);
                const float d = 0.0012f + 0.004f * depth * 0.5f, fb = 0.55f + 0.3f * depth;
                const cf z = std::polar (1.0f, -2.0f * kPi * hz * d);
                const cf delayed = z / (1.0f - fb * z);
                const cf h = 1.0f + m * (0.5f * (1.0f + delayed) - 1.0f);
                y = yOfDb (juce::Decibels::gainToDecibels (std::abs (h) * 0.6f, -60.0f));
                break;
            }
            case fx::Filter:
            {
                const float fc = get (FxfCutoff), k = 2.0f - 1.9f * get (FxfRes), m = get (FxfMix);
                const cf s (0.0f, hz / juce::jmax (fc, 1.0f));
                const cf den = s * s + k * s + 1.0f;
                cf h;
                switch (juce::roundToInt (get (FxfType)))
                {
                    case choices::FxHighPass: h = s * s / den; break;
                    case choices::FxBandPass: h = k * s / den; break;
                    case choices::FxNotch:    h = (s * s + 1.0f) / den; break;
                    default:                  h = 1.0f / den; break;
                }
                h = 1.0f + m * (h - 1.0f);
                y = yOfDb (juce::Decibels::gainToDecibels (std::abs (h), -60.0f));
                break;
            }
            case fx::Eq:
                y = yOfDb (EqFx::responseDb (eqp, 48000.0, hz));
                break;
            case fx::Reverb:
            {
                const float lc = get (RevLowCut), hc = get (RevHighCut);
                const cf sl (0.0f, hz / lc), sh (0.0f, hz / hc);
                const cf hp = lc > 20.5f ? sl * sl / (sl * sl + 1.41421f * sl + 1.0f) : cf (1.0f);
                const cf lp = hc < 19900.0f ? 1.0f / (sh * sh + 1.41421f * sh + 1.0f) : cf (1.0f);
                y = yOfDb (juce::Decibels::gainToDecibels (std::abs (hp * lp), -60.0f));
                break;
            }
            case fx::Pump:
            {
                static const double beats[] = { 2.0, 1.0, 0.5, 0.25 };
                const double cyc = beats[juce::jlimit (0, 3, juce::roundToInt (get (PumpRate)))];
                const double beat = x * 4.0;
                const float p = (float) (beat / cyc - std::floor (beat / cyc));
                float duck;
                if (p < 0.02f) duck = p / 0.02f;
                else { const float r = juce::jmax (0.0f, 1.0f - (p - 0.02f) / 0.62f); duck = r * r * (3.0f - 2.0f * r); }
                y = 0.1f + 0.8f * get (PumpAmount) * duck;
                break;
            }
            case fx::Compressor:
            {
                const float in = -60.0f + 60.0f * x, th = get (CompThreshold), ratio = juce::jmax (1.0f, get (CompRatio));
                const float out = (in < th ? in : th + (in - th) / ratio) + get (CompGain);
                y = (6.0f - juce::jlimit (-60.0f, 6.0f, out)) / 66.0f;
                break;
            }
            default: break;
        }
        const float px = a.getX() + a.getWidth() * x, py = a.getY() + a.getHeight() * juce::jlimit (0.0f, 1.0f, y);
        if (i == 0) path.startNewSubPath (px, py); else path.lineTo (px, py);
    }
    return path;
}

std::vector<FxGraph::Handle> FxGraph::handles() const
{
    if (mini)
        return {};
    switch (effect)
    {
        case fx::Eq:         return { { EqLowFreq, EqLowGain, "Low" }, { EqMidFreq, EqMidGain, "Mid" }, { EqHighFreq, EqHighGain, "High" } };
        case fx::Filter:     return { { FxfCutoff, FxfRes, "Cutoff" } };
        case fx::Reverb:     return { { RevLowCut, -1, "Low cut" }, { RevHighCut, -1, "High cut" } };
        case fx::Compressor: return { { CompThreshold, CompRatio, "Threshold" } };
        default:             return {};
    }
}

juce::Point<float> FxGraph::handlePosition (int index) const
{
    const auto a = plotArea();
    const auto hs = handles();
    if (index < 0 || index >= (int) hs.size())
        return {};
    const auto& h = hs[(size_t) index];
    float lo = 0.0f, hi = 0.0f;
    dbRange (effect, lo, hi);
    if (effect == fx::Eq)
        return { xOfHz (get (h.xParam)), a.getY() + a.getHeight() * (hi - get (h.yParam)) / (hi - lo) };
    if (effect == fx::Compressor)
    {
        const float th = get (CompThreshold);
        return { a.getX() + a.getWidth() * (th + 60.0f) / 60.0f,
                 a.getY() + a.getHeight() * (6.0f - juce::jlimit (-60.0f, 6.0f, th + get (CompGain))) / 66.0f };
    }
    // Filter and reverb: the point sits on the curve at its frequency (-3 dB for the reverb cuts).
    const float x = xOfHz (get (h.xParam));
    if (effect == fx::Reverb)
        return { x, a.getY() + a.getHeight() * (hi + 3.0f) / (hi - lo) };
    const float fc = get (FxfCutoff), k = 2.0f - 1.9f * get (FxfRes);
    const float peakDb = juce::Decibels::gainToDecibels (1.0f / juce::jmax (0.05f, k), -60.0f);
    const int t = juce::roundToInt (get (FxfType));
    const float db = t == choices::FxBandPass ? 0.0f : (t == choices::FxNotch ? -30.0f : peakDb);
    juce::ignoreUnused (fc);
    return { x, a.getY() + a.getHeight() * (hi - juce::jlimit (lo, hi, db)) / (hi - lo) };
}

void FxGraph::dragHandleTo (int index, juce::Point<float> pos)
{
    const auto hs = handles();
    if (index < 0 || index >= (int) hs.size())
        return;
    const auto a = plotArea();
    const auto& h = hs[(size_t) index];
    float lo = 0.0f, hi = 0.0f;
    dbRange (effect, lo, hi);
    switch (effect)
    {
        case fx::Eq:
            setParam (h.xParam, hzOfX (pos.x));
            setParam (h.yParam, hi - (hi - lo) * (pos.y - a.getY()) / a.getHeight());
            break;
        case fx::Filter:
            setParam (FxfCutoff, hzOfX (pos.x));
            setParam (FxfRes, startY - (pos.y - dragStart.y) / 140.0f);   // drag up = more resonance
            break;
        case fx::Reverb:
            setParam (h.xParam, hzOfX (pos.x));
            break;
        case fx::Compressor:
            setParam (CompThreshold, -60.0f + 60.0f * (pos.x - a.getX()) / a.getWidth());
            setParam (CompRatio, startY - (pos.y - dragStart.y) / 8.0f);   // drag up = higher ratio
            break;
        default: break;
    }
}

int FxGraph::hitHandle (juce::Point<float> p) const
{
    int best = -1;
    float bestD = 11.0f;
    for (int i = 0; i < (int) handles().size(); ++i)
    {
        const float d = handlePosition (i).getDistanceFrom (p);
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

juce::String FxGraph::valueTag (int index) const
{
    const auto hs = handles();
    if (index < 0 || index >= (int) hs.size())
        return {};
    const auto& h = hs[(size_t) index];
    switch (effect)
    {
        case fx::Eq:
            return h.name + ": " + hzText (get (h.xParam)) + "  " + dbText (get (h.yParam))
                   + (index == 1 ? "  Q " + juce::String (get (EqMidQ), 2) : juce::String());
        case fx::Filter:     return "Cutoff " + hzText (get (FxfCutoff)) + "  Res " + juce::String (juce::roundToInt (get (FxfRes) * 100.0f)) + " %";
        case fx::Reverb:     return h.name + ": " + hzText (get (h.xParam));
        case fx::Compressor: return "Threshold " + dbText (get (CompThreshold)) + "  Ratio " + juce::String (get (CompRatio), 1) + ":1";
        default:             return {};
    }
}

void FxGraph::mouseDown (const juce::MouseEvent& e)
{
    active = hitHandle (e.position);
    if (active < 0)
        return;
    if (onTouch) onTouch();
    dragStart = e.position;
    startY = effect == fx::Filter ? get (FxfRes) : (effect == fx::Compressor ? get (CompRatio) : 0.0f);
    const auto h = handles()[(size_t) active];
    for (int p : { h.xParam, h.yParam })
        if (p >= 0)
            state.getParameter (spec (p).id)->beginChangeGesture();
    repaint();
}

void FxGraph::mouseDrag (const juce::MouseEvent& e)
{
    if (active >= 0)
    {
        dragHandleTo (active, e.position);
        repaint();
    }
}

void FxGraph::mouseUp (const juce::MouseEvent&)
{
    if (active >= 0)
    {
        const auto h = handles()[(size_t) active];
        for (int p : { h.xParam, h.yParam })
            if (p >= 0)
                state.getParameter (spec (p).id)->endChangeGesture();
    }
    hover = active;
    active = -1;
    repaint();
}

void FxGraph::mouseMove (const juce::MouseEvent& e)
{
    const int h = hitHandle (e.position);
    if (h != hover)
    {
        hover = h;
        setMouseCursor (h >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void FxGraph::mouseExit (const juce::MouseEvent&)
{
    if (hover >= 0) { hover = -1; repaint(); }
}

void FxGraph::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int i = hitHandle (e.position);
    if (i < 0)
        return;
    const auto h = handles()[(size_t) i];
    for (int p : { h.xParam, h.yParam })
        if (p >= 0)
        {
            auto* par = state.getParameter (spec (p).id);
            par->beginChangeGesture();
            par->setValueNotifyingHost (par->getDefaultValue());
            par->endChangeGesture();
        }
    repaint();
}

void FxGraph::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int i = hitHandle (e.position);
    const int p = effect == fx::Eq && i == 1 ? EqMidQ : (effect == fx::Filter && i == 0 ? FxfRes : -1);
    if (p < 0)
        return;
    const float step = p == EqMidQ ? 0.25f * get (EqMidQ) : 0.05f;
    auto* par = state.getParameter (spec (p).id);
    par->beginChangeGesture();
    setParam (p, get (p) + (w.deltaY > 0 ? step : -step));
    par->endChangeGesture();
    hover = i;
    repaint();
}

void FxGraph::paint (juce::Graphics& g)
{
    const bool on = isOnParam (state, effect);
    const auto colour = on ? fxColour (effect) : mini ? colours::faint : colours::dim;
    const auto a = plotArea();

    if (! mini)
    {
        if (isFrequencyGraph (effect))
        {
            for (auto [f, name] : { std::pair<float, const char*> { 50.0f, "50" }, { 100.0f, "100" }, { 200.0f, "200" }, { 500.0f, "500" },
                                    { 1000.0f, "1k" }, { 2000.0f, "2k" }, { 5000.0f, "5k" }, { 10000.0f, "10k" } })
            {
                g.setColour (colours::track);
                g.fillRect (xOfHz (f), a.getY(), 1.0f, a.getHeight());
                text (g, name, { xOfHz (f) + 5, a.getBottom() - 15, 40, 14 }, colours::faint, juce::Justification::centredLeft, 12.0f);
            }
            float lo = 0.0f, hi = 0.0f;
            dbRange (effect, lo, hi);
            g.setColour (colours::track);
            g.fillRect (a.getX(), a.getY() + a.getHeight() * hi / (hi - lo), a.getWidth(), 1.0f);   // 0 dB
        }
        else
        {
            g.setColour (colours::track);
            for (float f : { 0.25f, 0.5f, 0.75f })
                g.fillRect (a.getX(), a.getY() + a.getHeight() * f, a.getWidth(), 1.0f);
        }
    }

    if (effect == fx::Delay)
    {
        // Echoes: one bar per repeat, height from the feedback; ping-pong alternates sides.
        static const std::array<double, 12> beats = [] {
            std::array<double, 12> b {};
            for (int i = 0; i < 12; ++i)
                b[(size_t) i] = choices::divisionToBeats (choices::delayTimes()[i]);
            return b;
        }();
        const double step = beats[(size_t) juce::jlimit (0, 11, juce::roundToInt (get (DlyTime)))];
        const float fb = get (DlyFeedback), mix = juce::jmax (0.15f, get (DlyMix));
        const bool ping = juce::roundToInt (get (DlyMode)) == choices::PingPong;
        const float spacing = (float) juce::jlimit (0.04, 0.3, step / 4.0) * a.getWidth();
        float level = 1.0f;
        for (int i = 0; i < 14 && level > 0.03f; ++i)
        {
            const float x = a.getX() + 2.0f + spacing * (float) i;
            if (x > a.getRight() - 3.0f) break;
            const float h = a.getHeight() * 0.9f * level * (i == 0 ? 1.0f : mix);
            const float w = mini ? 3.0f : juce::jlimit (3.0f, 26.0f, spacing * 0.28f);
            const bool rightSide = ping && i % 2 == 0 && i > 0;   // ping-pong: every other echo on the other side
            g.setColour (colour.withAlpha (i == 0 ? 0.55f : (rightSide ? 0.6f : 1.0f)));
            g.fillRect (x, a.getBottom() - h, w, h);
            if (i > 0)
                level *= fb;
        }
        return;
    }

    const auto path = curvePath();
    if (! mini && effect != fx::Distortion && effect != fx::Chorus && effect != fx::Compressor)
    {
        juce::Path fill (path);
        fill.lineTo (a.getRight(), a.getBottom());
        fill.lineTo (a.getX(), a.getBottom());
        fill.closeSubPath();
        g.setColour (colour.withAlpha (0.12f));
        g.fillPath (fill);
    }
    if (effect == fx::Chorus && ! mini)
    {
        // Right channel, a quarter cycle later.
        juce::Path right;
        const float cycles = juce::jlimit (0.5f, 8.0f, get (ChoRate) * 2.0f), depth = juce::jmax (0.05f, get (ChoDepth));
        for (int i = 0; i <= 160; ++i)
        {
            const float x = (float) i / 160.0f;
            const float y = 0.5f - 0.4f * depth * std::sin (2.0f * kPi * x * cycles + kPi * 0.5f);
            const juce::Point<float> p (a.getX() + a.getWidth() * x, a.getY() + a.getHeight() * y);
            if (i == 0) right.startNewSubPath (p); else right.lineTo (p);
        }
        g.setColour (colour.withAlpha (0.35f));
        g.strokePath (right, juce::PathStrokeType (1.5f));
    }
    g.setColour (colour);
    g.strokePath (path, juce::PathStrokeType (mini ? 1.8f : 2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (effect == fx::Compressor && ! mini && get (Squash) > 0.005f)
    {
        text (g, "+ Squash " + juce::String (juce::roundToInt (get (Squash) * 100.0f)) + " %", a.withTop (a.getBottom() - 18).withTrimmedLeft (6), colours::dim, juce::Justification::centredLeft, 13.0f);
    }

    // Draggable points.
    const auto hs = handles();
    const int shown = active >= 0 ? active : hover;
    for (int i = 0; i < (int) hs.size(); ++i)
    {
        const auto p = handlePosition (i);
        const bool sel = i == shown;
        const float rad = sel ? 7.0f : 6.0f;
        g.setColour (sel ? colour : colours::well);
        g.fillEllipse (p.x - rad, p.y - rad, rad * 2.0f, rad * 2.0f);
        g.setColour (colour);
        g.drawEllipse (p.x - rad, p.y - rad, rad * 2.0f, rad * 2.0f, 2.0f);
        if (! sel)
            g.fillEllipse (p.x - 2.0f, p.y - 2.0f, 4.0f, 4.0f);
    }
    if (shown >= 0)
    {
        const auto tag = valueTag (shown);
        const float w = textWidth (tag, 13.5f, true) + 18;
        const auto p = handlePosition (shown);
        const juce::Rectangle<float> box (juce::jlimit (a.getX(), a.getRight() - w, p.x - w * 0.5f), p.y > a.getY() + 36 ? p.y - 34 : p.y + 12, w, 22.0f);
        g.setColour (colours::ink);
        g.fillRoundedRectangle (box, 3.0f);
        text (g, tag, box, juce::Colour (0xff0c0d0e), juce::Justification::centred, 13.5f, true);
    }
}

// =================================================================================================
namespace
{
struct EffectKnob { int param; const char* name; int target; };   // target: what a macro can move it as, or -1
std::vector<EffectKnob> knobsOf (int effect)
{
    switch (effect)
    {
        case fx::Distortion: return { { DistDrive, "Drive", choices::DstDistDrive }, { DistTone, "Tone", -1 }, { DistMix, "Mix", choices::DstDistMix } };
        case fx::Chorus:     return { { ChoRate, "Rate", -1 }, { ChoDepth, "Depth", -1 }, { ChoMix, "Mix", choices::DstModFxMix } };
        case fx::Phaser:     return { { PhaRate, "Rate", -1 }, { PhaDepth, "Depth", -1 }, { PhaMix, "Mix", choices::DstModFxMix } };
        case fx::Flanger:    return { { FlaRate, "Rate", -1 }, { FlaDepth, "Depth", -1 }, { FlaMix, "Mix", choices::DstModFxMix } };
        case fx::Filter:     return { { FxfCutoff, "Cutoff", -1 }, { FxfRes, "Resonance", -1 }, { FxfMix, "Mix", -1 } };
        case fx::Eq:         return { { EqLowFreq, "Low freq", -1 }, { EqLowGain, "Low", -1 }, { EqMidFreq, "Mid freq", -1 }, { EqMidGain, "Mid", -1 },
                                      { EqMidQ, "Mid width (Q)", -1 }, { EqHighFreq, "High freq", -1 }, { EqHighGain, "High", -1 } };
        case fx::Pump:       return { { PumpAmount, "Amount", -1 } };
        case fx::Delay:      return { { DlyFeedback, "Feedback", -1 }, { DlyMix, "Mix", choices::DstDelayMix } };
        case fx::Reverb:     return { { RevSize, "Size", -1 }, { RevDamp, "Damping", -1 }, { RevLowCut, "Low cut", -1 }, { RevHighCut, "High cut", -1 },
                                      { RevMix, "Mix", choices::DstReverbMix } };
        case fx::Compressor: return { { Squash, "Squash", -1 }, { CompThreshold, "Threshold", -1 }, { CompRatio, "Ratio", -1 }, { CompAttack, "Attack", -1 },
                                      { CompRelease, "Release", -1 }, { CompGain, "Gain", -1 } };
        default:             return {};
    }
}

std::vector<int> choicesOf (int effect)
{
    switch (effect)
    {
        case fx::Distortion: return { DistType, DistKeepLow };
        case fx::Filter:     return { FxfType };
        case fx::Pump:       return { PumpRate };
        case fx::Delay:      return { DlyMode, DlyTime };
        default:             return {};
    }
}
} // namespace

EffectKey::EffectKey (FxRack& r, int s) : Key ({}, place::effectKey (s)), rack (r), slot (s)
{
    fontSize = 13.5f;
    setTooltip ("Click: show this effect.   Click the lamp: on / off.   Drag sideways: change the order");
}

void EffectKey::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    down = true;
    moved = false;
    held = rack.order()[(size_t) slot];
    if (e.x > getWidth() - 38) { held = -1; rack.toggle (rack.order()[(size_t) slot]); }
    else rack.select (held);
    repaint();
}

void EffectKey::mouseDrag (const juce::MouseEvent& e)
{
    if (held < 0 || (! moved && std::abs (e.getDistanceFromDragStartX()) < 8)) return;
    moved = true;
    rack.dragTo (held, e.getEventRelativeTo (&rack).x);
}

EffectSlot::EffectSlot (FxRack& r, State& s, int e) : effect (e), rack (r), mini (s, e, true)
{
    addAndMakeVisible (mini);
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    setTooltip (fx::names()[e] + ": drag to change the order, double-click to switch on / off");
}

void EffectSlot::paint (juce::Graphics& g)
{
    if (! chosen) return;
    g.setColour (juce::Colours::white.withAlpha (0.075f));
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (3, 0), 4.0f);
}

void EffectSlot::mouseDown (const juce::MouseEvent& e) { if (! e.mods.isPopupMenu()) rack.select (effect); }
void EffectSlot::mouseDrag (const juce::MouseEvent& e) { if (std::abs (e.getDistanceFromDragStartX()) >= 8) rack.dragTo (effect, e.getEventRelativeTo (&rack).x); }
void EffectSlot::mouseDoubleClick (const juce::MouseEvent&) { rack.toggle (effect); }

// =================================================================================================
FxRack::FxRack (State& s) : state (s)
{
    for (int e = 0; e < fx::NumEffects; ++e)
    {
        const auto on = [this, e] { if (! isOnParam (state, e)) toggle (e); };   // an effect that is off would not react
        graphs.push_back (std::make_unique<FxGraph> (state, e, false));
        graphs.back()->setBounds (place::effects.getX() + 12, place::effects.getY() + 40, place::effects.getWidth() - 24, 146);
        graphs.back()->onTouch = on;
        addChildComponent (*graphs.back());
        slots.push_back (std::make_unique<EffectSlot> (*this, state, e));
        addAndMakeVisible (*slots.back());
        keys.push_back (std::make_unique<EffectKey> (*this, e));
        addAndMakeVisible (*keys.back());

        auto& set = controls[(size_t) e];
        const auto list = knobsOf (e);
        for (size_t i = 0; i < list.size(); ++i)
        {
            auto k = std::make_unique<Knob> (state, list[i].param, list[i].name, juce::Point<int>(), place::kLoose, 126);
            k->place ({ place::kWidth / 2 + juce::roundToInt (((float) i - (float) (list.size() - 1) * 0.5f) * (float) place::kLooseStep), place::kLooseY });
            k->onTouch = on;
            if (list[i].target >= 0) macroTargets.push_back ({ list[i].target, k.get() });
            set.knobs.push_back (std::move (k));
            addChildComponent (*set.knobs.back());
        }
        for (int p : choicesOf (e))
        {
            auto c = std::make_unique<Pick> (state, p, colours::text, 15.5f);
            if (p == DistKeepLow)
            {
                c->setWords ("Low end: distorted", "Low end: clean");
                c->setTooltip ("Clean: distorts only above about 160 Hz, so the sub stays solid");
            }
            c->onWidth = [this] (int) { layoutPicks(); };
            set.picks.push_back (std::move (c));
            addChildComponent (*set.picks.back());
        }
    }
    onOff.onPress = [this] { toggle (selected); };
    onOff.setTooltip ("Switch the shown effect on or off");
    addAndMakeVisible (onOff);
    shownOrder.fill (-1);
    setBounds (0, 0, place::kWidth, place::kHeight);
    setInterceptsMouseClicks (false, true);
    const int first = juce::jlimit (0, (int) fx::NumEffects - 1, (int) state.state.getProperty ("uiEffect", (int) fx::Distortion));
    select (first);
    refresh();
}

void FxRack::select (int effect)
{
    if (effect < 0 || effect >= fx::NumEffects) return;
    selected = effect;
    state.state.setProperty ("uiEffect", effect, nullptr);
    for (int e = 0; e < fx::NumEffects; ++e)
    {
        const bool show = e == effect;
        graphs[(size_t) e]->setVisible (show);
        for (auto& k : controls[(size_t) e].knobs) k->setVisible (show);
        for (auto& p : controls[(size_t) e].picks) p->setVisible (show);
        slots[(size_t) e]->setChosen (show);
    }
    layoutPicks();
    refresh();
    repaint (0, 0, place::kWidth, place::output.getY() - 16);
}

void FxRack::layoutPicks()
{
    const int y = place::effects.getY() + 13;
    int x = place::effects.getX() + 20 + juce::roundToInt (textWidth (fx::names()[selected], 20.0f, true)) + 18;
    onOff.setBounds (x, y + 1, 44, 24);
    x += 44 + 22;
    for (auto& p : controls[(size_t) selected].picks)
    {
        const int w = p->idealWidth();
        p->setBounds (x, y, w, 26);
        x += w + 16;
    }
}

void FxRack::layout()
{
    const auto o = order();
    for (int i = 0; i < fx::NumEffects; ++i)
    {
        const int e = o[(size_t) i];
        keys[(size_t) i]->setLabel (fx::names()[e]);
        auto& slot = *slots[(size_t) e];
        slot.setBounds (place::effectKey (i).getX(), place::effects.getY() + 190, 111, 78);
    }
    shownOrder = o;
    repaint (place::effects);
}

void FxRack::refresh()
{
    if (order() != shownOrder) layout();
    for (int i = 0; i < fx::NumEffects; ++i) keys[(size_t) i]->setLit (isOnParam (state, shownOrder[(size_t) i]));
    for (auto& s : slots) s->mini.refresh();
    graphs[(size_t) selected]->refresh();
    const bool on = isOnParam (state, selected);
    onOff.setLabel (on ? "On" : "Off");
    onOff.setOn (on);
    for (auto& k : controls[(size_t) selected].knobs) k->refresh();
    for (auto& p : controls[(size_t) selected].picks) p->refresh();
}

fx::Order FxRack::order() const { return PresetManager::getFxOrder (state); }

void FxRack::toggle (int effect)
{
    const int p = fx::onParam (effect);
    setOnce (state, p, plainValue (state, p) >= 0.5f ? 0.0f : 1.0f);
    refresh();
}

void FxRack::dragTo (int effect, int x)
{
    auto o = order();
    const int target = juce::jlimit (0, (int) fx::NumEffects - 1, (x - place::effectKey (0).getX()) / (place::effectKey (1).getX() - place::effectKey (0).getX()));
    std::vector<int> v (o.begin(), o.end());
    const auto it = std::find (v.begin(), v.end(), effect);
    if (it == v.end() || it - v.begin() == target) return;
    v.erase (it);
    v.insert (v.begin() + target, effect);
    std::copy (v.begin(), v.end(), o.begin());
    PresetManager::setFxOrder (state, o);
    refresh();
}

void FxRack::paint (juce::Graphics& g)
{
    const auto d = place::effects.toFloat();
    text (g, fx::names()[selected], { d.getX() + 20, d.getY() + 12, 200, 28 }, colours::text, juce::Justification::centredLeft, 20, true);
    text (g, "drag an effect to change the order", { d.getRight() - 320, d.getY() + 12, 300, 28 }, colours::dim, juce::Justification::centredRight, 14.5f);
    for (const auto& k : controls[(size_t) selected].knobs) skin->drawPart (g, Skin::LooseKnob, k->middle().toFloat());
    g.setColour (colours::faint);
    for (int i = 1; i < fx::NumEffects; ++i)
    {
        const float x = (float) place::effectKey (i).getX() - 3, y = d.getY() + 229;
        juce::Path p;
        p.startNewSubPath (x - 2, y - 4); p.lineTo (x + 2, y); p.lineTo (x - 2, y + 4);
        g.strokePath (p, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}
} // namespace volt::ui
