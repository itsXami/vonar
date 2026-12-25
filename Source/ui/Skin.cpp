#include "Skin.h"
#include "VoltSkinData.h"

namespace volt::ui
{
namespace
{
juce::Image load (const char* data, int size) { return juce::ImageFileFormat::loadFrom (data, (size_t) size); }
}

Skin::Skin()
{
    using namespace VoltSkinData;
    parts = { load (fader_png, fader_pngSize), load (knob_png, knob_pngSize), load (lamp_png, lamp_pngSize), load (lamp_small_png, lamp_small_pngSize) };
}

// Averages all pixels that fall into a new one. Interpolating between a few of them would make the fine grain flicker.
juce::Image Skin::shrink (const juce::Image& source, int w, int h)
{
    const auto from = source.convertedToFormat (juce::Image::RGB);
    juce::Image out (juce::Image::RGB, w, h, false, juce::SoftwareImageType());
    const juce::Image::BitmapData in (from, juce::Image::BitmapData::readOnly);
    juce::Image::BitmapData to (out, juce::Image::BitmapData::writeOnly);
    const float sx = (float) from.getWidth() / (float) w, sy = (float) from.getHeight() / (float) h;
    std::vector<float> row ((size_t) w * 3), sum ((size_t) w * 3);
    const auto squeeze = [&] (int y) {
        const auto* line = in.getLinePointer (y);
        for (int x = 0; x < w; ++x)
        {
            const float a = (float) x * sx, b = std::min ((float) from.getWidth(), a + sx);
            float c[3] {};
            for (int k = (int) a; (float) k < b; ++k)
            {
                const float part = std::min (b, (float) k + 1.0f) - std::max (a, (float) k);
                for (int i = 0; i < 3; ++i) c[i] += part * (float) line[k * in.pixelStride + i];
            }
            for (int i = 0; i < 3; ++i) row[(size_t) (x * 3 + i)] = c[i] / (b - a);
        }
    };
    int squeezed = -1;
    for (int y = 0; y < h; ++y)
    {
        const float a = (float) y * sy, b = std::min ((float) from.getHeight(), a + sy);
        std::fill (sum.begin(), sum.end(), 0.0f);
        for (int k = (int) a; (float) k < b; ++k)
        {
            if (k != squeezed) { squeeze (k); squeezed = k; }
            const float part = (std::min (b, (float) k + 1.0f) - std::max (a, (float) k)) / (b - a);
            for (size_t i = 0; i < sum.size(); ++i) sum[i] += part * row[i];
        }
        auto* line = to.getLinePointer (y);
        for (int x = 0; x < w; ++x)
            for (int i = 0; i < 3; ++i) line[x * to.pixelStride + i] = (juce::uint8) juce::jlimit (0.0f, 255.0f, sum[(size_t) (x * 3 + i)] + 0.5f);
    }
    return out;
}

void Skin::drawPlate (juce::Graphics& g, Plate plate)
{
    auto& p = plates[(size_t) plate];
    if (p.full.isNull())   // decoded when the page is first shown
    {
        using namespace VoltSkinData;
        p.full = plate == Synth ? load (plate_synth_jpg, plate_synth_jpgSize) : plate == Mod ? load (plate_mod_jpg, plate_mod_jpgSize) : load (plate_fx_jpg, plate_fx_jpgSize);
        if (p.full.isNull()) return;
    }
    const int pixels = juce::roundToInt ((float) place::kWidth * g.getInternalContext().getPhysicalPixelScaleFactor());
    if (pixels != p.pixels)
    {
        p.pixels = pixels;
        p.scaled = pixels < p.full.getWidth() ? shrink (p.full, pixels, juce::roundToInt ((float) p.full.getHeight() * (float) pixels / (float) p.full.getWidth())) : p.full;
    }
    g.setOpacity (1.0f);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (p.scaled, juce::AffineTransform::scale ((float) place::kWidth / (float) p.scaled.getWidth(), (float) place::kHeight / (float) p.scaled.getHeight()));
}

void Skin::drawPart (juce::Graphics& g, Part part, juce::Point<float> c)
{
    // The point of each picture (which has two pixels per unit) that belongs on `c`.
    static const juce::Point<float> middle[] = { { 36, 35 }, { 59, 59 }, { 18.5f, 12 }, { 15, 12 } };
    g.setOpacity (1.0f);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageTransformed (parts[(size_t) part], juce::AffineTransform::scale (0.5f).translated (c - middle[part]));
}
} // namespace volt::ui
