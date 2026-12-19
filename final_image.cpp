#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <string>
#include <algorithm>


namespace {


struct Shot {
    const char* id;
    int frames;
};


constexpr Shot shots[] = {
    {"S56", 72}, {"S57", 72}, {"S58", 84}, {"S59", 60}, {"S60", 48}
};


bool parseInt(const char* text, int& value, int minimum) {
    if (text == nullptr || *text == '\0') return false;
    char* end = nullptr;
    const long parsed = std::strtol(text, &end, 10);
    if (end == text || *end != '\0' || parsed < minimum || parsed > 2147483647L) return false;
    value = static_cast<int>(parsed);
    return true;
}


uint32_t hashValue(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}


struct Image {
    int w;
    int h;
    std::vector<unsigned char>& pixels;


    void pixel(int x, int y, float r, float g, float b, float alpha = 1.0f) {
        if (x < 0 || x >= w || y < 0 || y >= h) return;
        alpha = std::clamp(alpha, 0.0f, 1.0f);
        const std::size_t p = (static_cast<std::size_t>(y) * static_cast<std::size_t>(w)
                             + static_cast<std::size_t>(x)) * 3;
        pixels[p] = static_cast<unsigned char>(std::clamp(
            r * 255.0f * alpha + pixels[p] * (1.0f - alpha), 0.0f, 255.0f));
        pixels[p + 1] = static_cast<unsigned char>(std::clamp(
            g * 255.0f * alpha + pixels[p + 1] * (1.0f - alpha), 0.0f, 255.0f));
        pixels[p + 2] = static_cast<unsigned char>(std::clamp(
            b * 255.0f * alpha + pixels[p + 2] * (1.0f - alpha), 0.0f, 255.0f));
    }


    void rect(int x0, int y0, int x1, int y1,
              float r, float g, float b, float alpha = 1.0f) {
        x0 = std::clamp(x0, 0, w);
        x1 = std::clamp(x1, 0, w);
        y0 = std::clamp(y0, 0, h);
        y1 = std::clamp(y1, 0, h);
        for (int y = y0; y < y1; ++y)
            for (int x = x0; x < x1; ++x)
                pixel(x, y, r, g, b, alpha);
    }


    void disc(float cx, float cy, float radius,
              float r, float g, float b, float alpha = 1.0f) {
        if (radius <= 0.0f) return;
        const int x0 = std::max(0, static_cast<int>(cx - radius - 1.0f));
        const int x1 = std::min(w, static_cast<int>(cx + radius + 2.0f));
        const int y0 = std::max(0, static_cast<int>(cy - radius - 1.0f));
        const int y1 = std::min(h, static_cast<int>(cy + radius + 2.0f));
        const float rr = radius * radius;
        for (int y = y0; y < y1; ++y)
            for (int x = x0; x < x1; ++x) {
                const float dx = static_cast<float>(x) - cx;
                const float dy = static_cast<float>(y) - cy;
                if (dx * dx + dy * dy <= rr) pixel(x, y, r, g, b, alpha);
            }
    }


    void line(float x0, float y0, float x1, float y1, float thickness,
              float r, float g, float b, float alpha = 1.0f) {
        const float dx = x1 - x0;
        const float dy = y1 - y0;
        const int steps = std::max(1, static_cast<int>(std::max(std::fabs(dx), std::fabs(dy))));
        const float radius = std::max(0.6f, thickness * 0.5f);
        for (int i = 0; i <= steps; ++i) {
            const float q = static_cast<float>(i) / static_cast<float>(steps);
            disc(x0 + dx * q, y0 + dy * q, radius, r, g, b, alpha);
        }
    }
};


void drawTitle(Image& im, float alpha) {
    const float scale = static_cast<float>(im.h) * 0.22f;
    const float left = static_cast<float>(im.w) * 0.305f;
    const float top = static_cast<float>(im.h) * 0.39f;
    const float gap = scale * 0.22f;
    const float stroke = std::max(1.5f, scale * 0.035f);
    const float r = 0.69f, g = 0.78f, b = 0.70f;


    auto seg = [&](float x0, float y0, float x1, float y1) {
        im.line(x0, y0, x1, y1, stroke, r, g, b, alpha);
    };


    const float letterW = scale * 0.68f;
    const float letterH = scale;
    for (int letter = 0; letter < 4; ++letter) {
        const float x = left + static_cast<float>(letter) * (letterW + gap);
        const float y0 = top;
        const float y1 = top + letterH;
        const float xm = x + letterW * 0.50f;
        const float xr = x + letterW;
        const float ym = top + letterH * 0.50f;


        if (letter == 0) { // E
            seg(x, y0, xr, y0);
            seg(x, y0, x, y1);
            seg(x, ym, xr * 0.0f + x + letterW * 0.82f, ym);
            seg(x, y1, xr, y1);
        } else if (letter == 1) { // C
            seg(xr, y0, x, y0);
            seg(x, y0, x, y1);
            seg(x, y1, xr, y1);
        } else if (letter == 2) { // H
            seg(x, y0, x, y1);
            seg(xr, y0, xr, y1);
            seg(x, ym, xr, ym);
        } else { // O
            seg(x, y0, xr, y0);
            seg(x, y0, x, y1);
            seg(xr, y0, xr, y1);
            seg(x, y1, xr, y1);
        }
        (void)xm;
    }
}


void render(Image& im, const char* shot, double t, int frameIndex) {
    const int w = im.w;
    const int h = im.h;
    const float wf = static_cast<float>(w);
    const float hf = static_cast<float>(h);
    const float tf = static_cast<float>(t);
    const uint32_t shotHash = hashValue(
        static_cast<uint32_t>(shot[1]) * 131u + static_cast<uint32_t>(shot[2]) * 17u);
    const uint32_t frameHash = hashValue(shotHash ^ static_cast<uint32_t>(frameIndex));


    const bool isS56 = std::string(shot) == "S56";
    const bool isS57 = std::string(shot) == "S57";
    const bool isS58 = std::string(shot) == "S58";
    const bool isS59 = std::string(shot) == "S59";
    const bool isS60 = std::string(shot) == "S60";


    if (isS60) {
        im.rect(0, 0, w, h, 0.0f, 0.0f, 0.0f);
        const float fade = std::clamp((tf - 0.49f) / 0.51f, 0.0f, 1.0f);
        drawTitle(im, fade);


        // A single restrained water ring and its last faint reflection.
        const float cx = wf * 0.50f;
        const float cy = hf * 0.78f;
        const float ringProgress = std::clamp(tf * 1.8f, 0.0f, 1.0f);
        const float radius = hf * (0.008f + 0.075f * ringProgress);
        const float ringAlpha = 0.58f * (1.0f - 0.42f * tf);
        for (int k = 0; k < 96; ++k) {
            const float angle = 6.2831853f * static_cast<float>(k) / 96.0f;
            const float x = cx + std::cos(angle) * radius;
            const float y = cy + std::sin(angle) * radius * 0.29f;
            im.disc(x, y, std::max(0.8f, hf * 0.0018f),
                    0.28f, 0.40f, 0.35f, ringAlpha);
        }
        const float glintAlpha = 0.32f * (1.0f - tf);
        im.line(cx - wf * 0.035f, cy + hf * 0.012f,
                cx + wf * 0.035f, cy + hf * 0.012f,
                std::max(1.0f, hf * 0.002f), 0.42f, 0.49f, 0.42f, glintAlpha);
        return;
    }


    // Green-black station interior, open hatch glow, and dark flooded lower half.
    for (int y = 0; y < h; ++y) {
        const float yn = static_cast<float>(y) / static_cast<float>(std::max(1, h - 1));
        const float shade = 0.047f + 0.012f * std::max(0.0f, 1.0f - std::fabs(yn - 0.34f) * 2.2f);
        for (int x = 0; x < w; ++x)
            im.pixel(x, y, shade * 0.55f, shade * 0.94f, shade * 0.85f);
    }


    const float waterLine = hf * (isS59 ? 0.63f : 0.72f);
    im.rect(0, static_cast<int>(waterLine), w, h, 0.010f, 0.064f, 0.059f, 0.92f);


    const float hatchX = wf * 0.50f;
    const float hatchWidth = isS57 ? wf * 0.56f : wf * (0.26f + 0.04f * tf);
    const float hatchLeft = hatchX - hatchWidth * 0.5f;
    const float hatchRight = hatchX + hatchWidth * 0.5f;


    // Hard white opening with teal-lit shaft below.
    const float bloom = isS59 ? 1.0f : (isS57 ? 0.88f : 0.72f);
    im.rect(static_cast<int>(hatchLeft), 0, static_cast<int>(hatchRight),
            static_cast<int>(hf * 0.10f), 0.92f * bloom, 0.96f * bloom, 0.88f * bloom, 1.0f);
    im.rect(static_cast<int>(hatchLeft - wf * 0.05f), static_cast<int>(hf * 0.09f),
            static_cast<int>(hatchRight + wf * 0.05f), static_cast<int>(hf * 0.14f),
            0.16f, 0.20f, 0.17f, 1.0f);


    const int shaftBottom = static_cast<int>(waterLine);
    const int shaftTop = static_cast<int>(hf * 0.10f);
    for (int y = shaftTop; y < shaftBottom; ++y) {
        const float q = static_cast<float>(y - shaftTop) /
                        static_cast<float>(std::max(1, shaftBottom - shaftTop));
        const float half = hatchWidth * (0.25f + 0.40f * q);
        const float center = hatchX + std::sin(tf * 2.5f) * wf * 0.008f;
        const float alpha = (isS59 ? 0.095f : 0.075f) * (1.0f - 0.35f * q);
        im.line(center - half, static_cast<float>(y), center + half,
                static_cast<float>(y), std::max(1.0f, wf * 0.08f),
                0.42f, 0.54f, 0.43f, alpha);
    }


    // Water falling through the opening in sheets and distinct threads.
    const int threads = isS57 ? 15 : 11;
    for (int k = 0; k < threads; ++k) {
        const float q = static_cast<float>(k) / static_cast<float>(threads - 1);
        const float x = hatchLeft + hatchWidth * (0.12f + 0.76f * q);
        const float sway = std::sin(tf * 4.2f + static_cast<float>(k) * 0.7f) * wf * 0.006f;
        const float endY = waterLine - hf * 0.018f * static_cast<float>(k % 3);
        const float alpha = isS57 ? 0.78f : 0.54f;
        im.line(x + sway, hf * 0.11f, x - sway, endY,
                std::max(1.0f, wf * (isS57 ? 0.0032f : 0.0023f)),
                0.57f, 0.70f, 0.60f, alpha);
        const float dropY = hf * (0.18f + 0.48f * std::fmod(tf * 1.3f + q, 1.0f));
        im.disc(x + sway, dropY, std::max(1.0f, wf * 0.0025f),
                0.70f, 0.80f, 0.71f, 0.72f);
    }


    // Subtle amber lamps far below the opening; no warm light in the title shot.
    if (isS56 || isS59) {
        for (int row = 0; row < 3; ++row) {
            const float y = hf * (0.42f + 0.075f * static_cast<float>(row));
            for (int k = 0; k < 7; ++k) {
                const float x = wf * (0.12f + 0.126f * static_cast<float>(k));
                const float fade = isS59 ? std::max(0.0f, 1.0f - tf * 1.5f) : 0.52f;
                im.disc(x, y, std::max(1.0f, wf * 0.004f),
                        0.78f * fade, 0.31f * fade, 0.08f * fade, 0.80f);
            }
        }
    }


    if (isS57) {
        // Close hatch edge and hinge shapes; water pours over the lip.
        const float lipY = hf * (0.22f - 0.035f * tf);
        im.rect(static_cast<int>(wf * 0.12f), static_cast<int>(lipY),
                static_cast<int>(wf * 0.88f), static_cast<int>(lipY + hf * 0.035f),
                0.13f, 0.18f, 0.16f, 1.0f);
        im.line(wf * 0.12f, lipY, wf * 0.88f, lipY,
                std::max(2.0f, hf * 0.008f), 0.39f, 0.46f, 0.40f, 0.95f);
        for (int k = 0; k < 4; ++k) {
            const float x = wf * (0.22f + 0.18f * static_cast<float>(k));
            im.rect(static_cast<int>(x), static_cast<int>(lipY - hf * 0.045f),
                    static_cast<int>(x + wf * 0.035f), static_cast<int>(lipY + hf * 0.006f),
                    0.24f, 0.29f, 0.26f, 1.0f);
            im.disc(x + wf * 0.018f, lipY - hf * 0.021f,
                    std::max(1.0f, hf * 0.004f), 0.51f, 0.56f, 0.49f, 0.9f);
        }
        for (int k = 0; k < 16; ++k) {
            const float x = wf * (0.16f + 0.045f * static_cast<float>(k));
            const float start = lipY + hf * 0.025f;
            const float length = hf * (0.11f + 0.07f * std::fmod(tf + k * 0.21f, 1.0f));
            im.line(x, start, x + std::sin(tf * 5.0f + k) * wf * 0.004f,
                    start + length, std::max(1.0f, wf * 0.003f),
                    0.62f, 0.74f, 0.64f, 0.76f);
        }
    } else if (isS58) {
        // Distant edge-lit silhouette: only a continuous shadow shape, with no features.
        const float turn = std::clamp((tf - 0.48f) * 3.0f, 0.0f, 1.0f);
        const float cx = wf * 0.50f + turn * wf * 0.012f;
        const float crownY = hf * 0.20f;
        im.disc(cx, crownY + hf * 0.10f, wf * 0.074f,
                0.012f, 0.020f, 0.019f, 1.0f);
        im.disc(cx, crownY + hf * 0.10f, wf * 0.067f,
                0.010f, 0.016f, 0.015f, 1.0f);
        im.rect(static_cast<int>(cx - wf * 0.14f), static_cast<int>(hf * 0.39f),
                static_cast<int>(cx + wf * 0.14f), static_cast<int>(hf * 0.72f),
                0.010f, 0.018f, 0.017f, 1.0f);
        im.line(cx - wf * 0.071f, hf * 0.21f, cx - wf * 0.14f, hf * 0.41f,
                std::max(1.5f, wf * 0.006f), 0.73f, 0.82f, 0.71f, 0.75f);
        im.line(cx + wf * 0.071f, hf * 0.21f, cx + wf * 0.14f, hf * 0.41f,
                std::max(1.5f, wf * 0.006f), 0.73f, 0.82f, 0.71f, 0.75f);
        for (int k = 0; k < 9; ++k) {
            const float x = cx - wf * 0.11f + wf * 0.027f * static_cast<float>(k);
            const float y = hf * (0.39f + 0.035f * static_cast<float>(k % 4));
            im.line(x, y, x + std::sin(tf * 7.0f + k) * wf * 0.004f,
                    y + hf * 0.09f, std::max(1.0f, wf * 0.002f),
                    0.55f, 0.68f, 0.58f, 0.48f);
        }
        // The silhouette turns toward the dark once; the outline shifts, never revealing features.
        if (turn > 0.0f) {
            im.line(cx + wf * 0.062f, crownY + hf * 0.12f,
                    cx + wf * (0.086f + 0.012f * turn), crownY + hf * 0.15f,
                    std::max(1.0f, wf * 0.004f), 0.79f, 0.84f, 0.73f, 0.60f);
        }
    } else if (isS59) {
        // Pulling upward into blown daylight; lower water settles into a dark plane.
        const float climb = std::clamp(tf * 1.5f, 0.0f, 1.0f);
        const float cx = wf * 0.50f;
        const float silhouetteY = hf * (0.39f - 0.25f * climb);
        im.disc(cx, silhouetteY, wf * 0.046f,
                0.008f, 0.014f, 0.013f, 1.0f);
        im.rect(static_cast<int>(cx - wf * 0.09f), static_cast<int>(silhouetteY + hf * 0.045f),
                static_cast<int>(cx + wf * 0.09f), static_cast<int>(silhouetteY + hf * 0.28f),
                0.008f, 0.014f, 0.013f, 1.0f);
        im.line(cx - wf * 0.045f, silhouetteY, cx - wf * 0.09f,
                silhouetteY + hf * 0.07f, std::max(1.0f, wf * 0.004f),
                0.82f, 0.87f, 0.78f, 0.72f);
        im.line(cx + wf * 0.045f, silhouetteY, cx + wf * 0.09f,
                silhouetteY + hf * 0.07f, std::max(1.0f, wf * 0.004f),
                0.82f, 0.87f, 0.78f, 0.72f);


        const float lightAlpha = 0.10f + 0.23f * tf;
        im.rect(0, 0, w, static_cast<int>(hf * 0.19f),
                0.91f, 0.95f, 0.87f, 0.54f + 0.30f * tf);
        for (int k = 0; k < 10; ++k) {
            const float x = wf * (0.08f + 0.093f * static_cast<float>(k));
            im.line(x, hf * 0.12f, wf * 0.50f + (x - wf * 0.50f) * 1.8f,
                    waterLine, std::max(2.0f, wf * 0.045f),
                    0.60f, 0.70f, 0.58f, lightAlpha);
        }
        im.rect(0, static_cast<int>(waterLine), w, h, 0.007f, 0.033f, 0.031f, 0.84f);
        for (int k = 0; k < 7; ++k) {
            const float x = wf * (0.12f + 0.13f * static_cast<float>(k));
            im.line(x - wf * 0.025f, waterLine + hf * 0.025f,
                    x + wf * 0.025f, waterLine + hf * 0.025f,
                    std::max(1.0f, h / 400.0f), 0.12f, 0.19f, 0.17f, 0.30f);
        }
    }


    // A few quiet ripples outside the title shot, diminishing as the exit opens.
    if (isS56 || isS57 || isS58) {
        const float strength = isS58 ? 0.32f : 0.54f;
        for (int k = 0; k < 10; ++k) {
            const float x = wf * (0.08f + 0.092f * static_cast<float>(k));
            const float y = waterLine + hf * (0.025f + 0.006f * std::sin(tf * 4.0f + k));
            im.line(x - wf * 0.018f, y, x + wf * 0.018f, y,
                    std::max(1.0f, h / 360.0f), 0.22f, 0.38f, 0.33f, strength);
        }
    }


    // Deterministic subtle grain and vignette.
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const uint32_t noiseBits = hashValue(frameHash ^
                (static_cast<uint32_t>(x) * 374761393u) ^
                (static_cast<uint32_t>(y) * 668265263u));
            const float noise = (static_cast<float>(noiseBits & 255u) / 255.0f - 0.5f) * 0.010f;
            const float edge = std::max(0.0f, std::fabs(static_cast<float>(x) / wf - 0.5f) - 0.31f);
            const float darken = edge * 0.045f;
            const std::size_t p = (static_cast<std::size_t>(y) * static_cast<std::size_t>(w)
                                 + static_cast<std::size_t>(x)) * 3;
            for (int c = 0; c < 3; ++c) {
                const float value = static_cast<float>(im.pixels[p + static_cast<std::size_t>(c)]) / 255.0f
                                  + noise - darken;
                im.pixels[p + static_cast<std::size_t>(c)] =
                    static_cast<unsigned char>(std::clamp(value, 0.0f, 1.0f) * 255.0f);
            }
        }
    }
}


} // namespace


int main(int argc, char** argv) {
    if (argc != 7) {
        std::fprintf(stderr, "usage: render SHOT WIDTH HEIGHT TOTAL_FIRST COUNT\n");
        return 2;
    }


    const Shot* selected = nullptr;
    for (const Shot& shot : shots) {
        if (std::string(argv[1]) == shot.id) {
            selected = &shot;
            break;
        }
    }


    int width = 0;
    int height = 0;
    int total = 0;
    int first = 0;
    int count = 0;


    if (selected == nullptr ||
        !parseInt(argv[2], width, 1) ||
        !parseInt(argv[3], height, 1) ||
        !parseInt(argv[4], total, 2) ||
        !parseInt(argv[5], first, 0) ||
        !parseInt(argv[6], count, 1) ||
        static_cast<long long>(first) + static_cast<long long>(count) > total ||
        static_cast<unsigned long long>(width) * static_cast<unsigned long long>(height) >
            static_cast<unsigned long long>(static_cast<std::size_t>(-1)) / 3u) {
        std::fprintf(stderr, "invalid shot or arguments\n");
        return 2;
    }


    const std::size_t bytes = static_cast<std::size_t>(width) *
                              static_cast<std::size_t>(height) * 3u;
    std::vector<unsigned char> buffer(bytes, 0);
    Image image{width, height, buffer};


    const int end = first + count;
    for (int i = first; i < end; ++i) {
        if (i >= total) break;
        std::fill(buffer.begin(), buffer.end(), static_cast<unsigned char>(0));
        const double t = static_cast<double>(i) / static_cast<double>(total - 1);
        render(image, selected->id, t, i);
        if (std::fwrite(buffer.data(), 1, bytes, stdout) != bytes) {
            std::fprintf(stderr, "failed writing frame\n");
            return 2;
        }
    }
    return 0;
}
