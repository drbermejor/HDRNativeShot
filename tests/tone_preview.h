#pragma once

#include "../src/tone_mapping.h"
#include <DirectXPackedVector.h>
#include <gdiplus.h>

namespace tone_preview {
constexpr int width = 468, height = 264;
struct Rgb { float r, g, b; };

// A synthetic sunset, with a bright disc, atmospheric haze and specular reflections.
// One extra scanline carries the reference patches through the very same conversion.
inline std::vector<uint16_t> Scene() {
    std::vector<uint16_t> source(width * (height + 1) * 4);
    auto put = [&](int x, int y, Rgb color) {
        using DirectX::PackedVector::XMConvertFloatToHalf;
        auto* p = source.data() + (y * width + x) * 4;
        p[0] = XMConvertFloatToHalf(color.r);
        p[1] = XMConvertFloatToHalf(color.g);
        p[2] = XMConvertFloatToHalf(color.b);
        p[3] = 0x3c00;
    };
    for (int j = 0; j < height; ++j) {
        const float y = static_cast<float>(j) / height;
        for (int i = 0; i < width; ++i) {
            const float x = static_cast<float>(i) / width;
            const float dx = (x - 0.66f) * width / height;
            const float distance = std::hypot(dx, y - 0.395f);
            const float halo = std::exp(-5.0f * distance);
            const float t = std::min(y / 0.62f, 1.0f);
            Rgb color{0.018f + 1.20f*t*t + 1.8f*halo, 0.048f + 0.36f*t + 0.7f*halo, 0.20f + 0.22f*t};
            if (distance < 0.106f) color = {4.0f, 3.8f - 3.0f*y, 2.8f - 4.0f*y};
            for (int layer = 0; layer < 3; ++layer) {
                const float f = static_cast<float>(layer);
                const float u = x + 0.15f*f;
                const float ridge = 0.48f + 0.08f*f - 0.41f*std::abs(x - 0.63f) +
                    0.06f*std::sin(15*u) + 0.02f*std::sin(39*u) + 0.009f*std::sin(115*u) + 0.004f*std::sin(320*u);
                if (y > ridge) {
                    const float light = (0.25f + halo) * std::pow(0.3f, f);
                    color = {0.005f + light*0.42f, 0.014f + light*0.17f, 0.05f + light*0.29f};
                }
            }
            if (y >= 0.65f) {
                const float wave = std::sin(127.1f*j + 2.7f*std::sin(36*x)) + 0.5f*std::sin(37.8f*j - 83*x);
                const float shimmer = std::exp(-7.0f*std::abs(dx + 0.065f*wave)) * (1.6f - y);
                const float glint = std::min(3.9f, shimmer * (wave > 0.62f ? 5.0f : 0.9f));
                color = {0.04f + glint, 0.10f + 0.03f*wave + glint*0.48f, 0.23f + 0.04f*wave + glint*0.18f};
                if (shimmer > 0.49f && wave > 1.24f) color = {4, 4, 4};
            }
            put(i, j, color);
        }
    }
    int index = 0;
    for (float v : {0.18f, 0.5f, 1.0f, 1.5f, 2.0f, 4.0f}) put(index++, height, {v, v, v});
    for (auto color : {Rgb{4, 0.18f, 0.05f}, Rgb{4, 1, 0.07f}, Rgb{4, 3, 0.12f},
                       Rgb{0.04f, 4, 1}, Rgb{0.04f, 1, 4}, Rgb{1.8f, 0.1f, 4}})
        put(index++, height, color);
    return source;
}

inline void Write() {
    using namespace image_output;
    using namespace Gdiplus;
    GdiplusStartupInput input;
    ULONG_PTR token{};
    if (GdiplusStartup(&token, &input, nullptr) != Ok) throw std::runtime_error("GDI+ startup");
    struct Shutdown { ULONG_PTR token; ~Shutdown() { GdiplusShutdown(token); } } shutdown{token};
    constexpr int pageWidth = 1536, pageHeight = 988;
    std::vector<BYTE> page(pageWidth * pageHeight * 4);
    Bitmap bitmap(pageWidth, pageHeight, pageWidth * 4, PixelFormat32bppARGB, page.data());
    Graphics g(&bitmap);
    const Color light(241, 245, 251), muted(176, 193, 214), accent(97, 227, 203), ink(14, 23, 36);
    g.Clear(ink);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    auto label = [&](int x, int y, const std::wstring& text, float size, Color color,
                     bool bold = false, bool centered = false) {
        Font font(L"Segoe UI", size, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
        SolidBrush brush(color);
        StringFormat format;
        if (centered) format.SetAlignment(StringAlignmentCenter);
        if (g.DrawString(text.c_str(), -1, &font, PointF(static_cast<float>(x), static_cast<float>(y)),
                         &format, &brush) != Ok)
            throw std::runtime_error("preview text");
    };
    label(38, 22, L"HDRNativeShot    /    PRUEBA DE COLOR", 18, accent, true);
    label(32, 49, L"Una escena HDR, tres versiones SDR", 46, light, true);
    label(38, 114, L"Mismo fotograma sintético en las tres columnas. El blanco SDR equivale a 1× y el reflejo más brillante alcanza 4×.", 22, muted);
    const auto source = Scene();
    struct Column { ToneProfile profile; PCWSTR title, caption; };
    const Column columns[]{
        {ToneProfile::Adaptive, L"Adaptativo", L"Ajusta la imagen al pico de luz."},
        {ToneProfile::Desktop, L"Escritorio", L"Recorta las luces por encima de 1×."},
        {ToneProfile::Game, L"Juego HDR", L"Comprime las luces desde 0,8×."}
    };
    constexpr PCWSTR levels[]{L"0,18×", L"0,5×", L"1×", L"1,5×", L"2×", L"4×"};
    int left = 42;
    for (const auto& column : columns) {
        std::vector<BYTE> bgra;
        const float peak = ConvertScRgbToBgra(
            {reinterpret_cast<const BYTE*>(source.data()), source.size() * sizeof(uint16_t)},
            width * 8, {0, 0, width, height + 1}, 1, column.profile, bgra);
        if (std::abs(peak - 4.0f) > 1e-5f) throw std::runtime_error("preview peak");
        label(left - 6, 174, column.title, 33, light, true);
        label(left - 4, 222, column.caption, 21, muted);
        Bitmap scene(width, height, width * 4, PixelFormat32bppARGB, bgra.data());
        if (g.DrawImage(&scene, left, 266, width, height) != Ok) throw std::runtime_error("preview image");
        auto patch = [&](int index) {
            const auto* p = bgra.data() + (width * height + index) * 4;
            return Color(p[2], p[1], p[0]);
        };
        SolidBrush paper(patch(2));
        g.FillRectangle(&paper, left, 542, width, 80);
        label(left + 10, 549, L"Aa", 46, ink, true);
        label(left + 101, 555, L"Blanco de interfaz", 20, ink, true);
        label(left + 101, 583, L"Nivel sRGB", 17, ink);
        label(left + 335, 561, std::to_wstring(patch(2).GetR()) + L" / 255", 24, ink, true);
        label(left - 4, 651, L"Grises y reflejos", 23, light, true);
        label(left - 4, 811, L"Color intenso", 23, light, true);
        for (int i = 0; i < 6; ++i) {
            constexpr int step = width / 6;
            const int x = left + i * step;
            SolidBrush gray(patch(i)), color(patch(i + 6));
            g.FillRectangle(&gray, x, 726, step, 62);
            g.FillRectangle(&color, x, 857, step, 58);
            label(x + step/2, 689, levels[i], 19, muted, false, true);
            label(x + step/2, 741, std::to_wstring(patch(i).GetR()), 21, ink, true, true);
        }
        left += width + 24;
    }
    label(38, 938, L"Los valores en × indican intensidad lineal de entrada. Las cifras de los grises muestran la salida sRGB de 8 bits (0–255).", 20, muted);
    g.Flush(FlushIntentionSync);
    SaveSdrFile(std::filesystem::current_path() / L"HDRNativeShot-perfiles.png", {},
                pageWidth, pageHeight, pageWidth * 4, page);
}
} // namespace tone_preview
