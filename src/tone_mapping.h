#pragma once

#include "image_output.h"
#include <array>
#include <span>

namespace image_output {

// Read the mapped RGBA16F rows in place, including their original padding.
// Return the peak relative to SDR white for diagnostics in all three modes.
inline float ConvertScRgbToBgra(std::span<const BYTE> mapped, UINT rowPitch, RECT crop,
                               float white, ToneProfile profile, std::vector<BYTE>& bgra) {
    constexpr UINT pixelBytes = 8;
    if (!rowPitch || !std::isfinite(white) || white <= 0 ||
        crop.left < 0 || crop.top < 0 || crop.right <= crop.left || crop.bottom <= crop.top ||
        static_cast<UINT>(crop.right) > rowPitch / pixelBytes ||
        static_cast<size_t>(crop.bottom) > mapped.size() / rowPitch)
        throw winrt::hresult_invalid_argument(L"Fotograma scRGB no válido");
    const UINT width = crop.right - crop.left;
    const UINT height = crop.bottom - crop.top;
    bgra.resize(CheckedImageBytes(width, height, width * 4, 4));

    // Shared by concurrent monitor captures. Keep the white-dependent table local.
    static const auto linear = [] {
        std::array<float, 65536> table;
        for (size_t i = 0; i < table.size(); ++i)
            table[i] = std::max(0.0f, HalfToFloat(static_cast<uint16_t>(i)));
        return table;
    }();
    std::array<BYTE, 65536> direct;
    for (size_t i = 0; i < direct.size(); ++i)
        direct[i] = LinearToSrgbByte(linear[i] / white);

    const auto row = [&](UINT y) {
        return mapped.data() + (static_cast<size_t>(crop.top) + y) * rowPitch +
               static_cast<size_t>(crop.left) * pixelBytes;
    };
    struct Pixel { uint16_t r, g, b, a; };
    static_assert(sizeof(Pixel) == pixelBytes);
    const auto read = [](const BYTE* source) {
        Pixel pixel;
        std::memcpy(&pixel, source, sizeof(pixel));
        return pixel;
    };
    const auto luminance = [](float r, float g, float b) {
        return 0.2126f * r + 0.7152f * g + 0.0722f * b;
    };
    float peak = 0.0f;
    const auto measure = [&](Pixel p) {
        const float value = luminance(linear[p.r], linear[p.g], linear[p.b]);
        if (std::isfinite(value)) peak = std::max(peak, value);
    };

    // Only the original adaptive curve needs a peak pass before encoding.
    if (profile == ToneProfile::Adaptive) {
        for (UINT y = 0; y < height; ++y) {
            const auto* source = row(y);
            for (UINT x = 0; x < width; ++x, source += pixelBytes) measure(read(source));
        }
    }
    const bool adaptive = profile == ToneProfile::Adaptive && peak / white > 1.01f;
    const bool game = profile == ToneProfile::Game;
    const float knee = game ? 0.80f : 0.20f;
    const float range = 1.0f - knee;
    const float denominator = adaptive
        ? 1.0f - std::exp(-(std::clamp(peak / white, 1.01f, 16.0f) - knee) / range)
        : 1.0f;
    auto* out = bgra.data();
    for (UINT y = 0; y < height; ++y) {
        const auto* source = row(y);
        for (UINT x = 0; x < width; ++x, source += pixelBytes, out += 4) {
            const auto p = read(source);
            if (profile != ToneProfile::Adaptive) measure(p);
            out[3] = 255;
            if (adaptive || game) {
                const float r = linear[p.r] / white;
                const float g = linear[p.g] / white;
                const float b = linear[p.b] / white;
                const float level = game ? std::max(r, std::max(g, b)) : luminance(r, g, b);
                if (level > knee && std::isfinite(level)) {
                    // The game curve joins the identity with slope 1, approaches 1
                    // and scales RGB together so even the strongest channel fits.
                    const float excess = level - knee;
                    const float mappedLevel = game
                        ? knee + range * excess / (range + excess)
                        : knee + range * (1.0f - std::exp(-excess / range)) / denominator;
                    const float scale = mappedLevel / level;
                    out[0] = LinearToSrgbByte(b * scale);
                    out[1] = LinearToSrgbByte(g * scale);
                    out[2] = LinearToSrgbByte(r * scale);
                    continue;
                }
            }
            // Direct SDR conversion also handles NaN and infinities per channel.
            out[0] = direct[p.b];
            out[1] = direct[p.g];
            out[2] = direct[p.r];
        }
    }
    return peak / white;
}

} // namespace image_output
