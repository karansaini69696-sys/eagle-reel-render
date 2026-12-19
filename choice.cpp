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
    {"S50", 96}, {"S51", 84}, {"S52", 84},
    {"S53", 84}, {"S54", 72}, {"S55", 84}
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


void drawLamp(Image& im, float x, float y, float scale, float intensity) {
    im.disc(x, y, scale * 4.0f, 0.85f, 0.34f, 0.075f, 0.06f * intensity);
    im.rect(static_cast<int>(x - scale * 2.0f), static_cast<int>(y - scale * 0.5f),
            static_cast<int>(x + scale * 2.0f), static_cast<int>(y + scale * 0.7f),
            0.94f * intensity, 0.53f * intensity, 0.20f * intensity, 0.95f);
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


    // Green-black station atmosphere and faint upper fog.
    for (int y = 0; y < h; ++y) {
        const float yn = static_cast<float>(y) / static_cast<float>(std::max(1, h - 1));
        const float fog = 0.012f * std::max(0.0f, 1.0f - std::fabs(yn - 0.31f) * 2.1f);
        const float base = 0.043f + fog;
        for (int x = 0; x < w; ++x)
            im.pixel(x, y, base * 0.55f, base * 0.92f, base * 0.84f);
    }


    const float waterLine = hf * 0.68f;
    im.rect(0, static_cast<int>(waterLine), w, h, 0.012f, 0.066f, 0.061f, 0.90f);


    const bool isS50 = std::string(shot) == "S50";
    const bool isS51 = std::string(shot) == "S51";
    const bool isS52 = std::string(shot) == "S52";
    const bool isS53 = std::string(shot) == "S53";
    const bool isS54 = std::string(shot) == "S54";
    const bool isS55 = std::string(shot) == "S55";


    // Receding gallery bands, ceiling structure, and lamp rows.
    const int galleryCount = 4;
    for (int row = 0; row < galleryCount; ++row) {
        const float perspective = static_cast<float>(row) / static_cast<float>(galleryCount - 1);
        const int yy = static_cast<int>(hf * (0.15f + 0.15f * perspective));
        const int inset = static_cast<int>(wf * (0.04f + 0.06f * perspective));
        im.rect(inset, yy, w - inset, yy + std::max(2, h / 90),
                0.065f, 0.095f, 0.083f, 0.92f);


        const int lamps = 8;
        for (int k = 0; k < lamps; ++k) {
            const float x = wf * (0.10f + 0.80f * static_cast<float>(k) / static_cast<float>(lamps - 1));
            float intensity = 1.0f;
            if (isS55) {
                const float dyingFront = 1.0f - tf;
                const float lampPosition = static_cast<float>(k) / static_cast<float>(lamps - 1);
                intensity = std::clamp((lampPosition - dyingFront + 0.18f) * 5.5f, 0.0f, 1.0f);
                if (intensity < 0.12f) intensity = 0.0f;
            } else if (isS50 && row == 0 && k % 2 == 0) {
                intensity = 0.45f;
            }
            drawLamp(im, x, static_cast<float>(yy - h / 35), std::max(1.0f, hf * 0.008f), intensity);
        }
    }


    // Subtle shafts through humid air.
    for (int s = 0; s < 3; ++s) {
        const float x = wf * (0.20f + 0.30f * static_cast<float>(s));
        const float wobble = std::sin(tf * 3.5f + static_cast<float>(s)) * wf * 0.012f;
        im.line(x + wobble, hf * 0.22f, x - wf * 0.07f + wobble, waterLine,
                std::max(2.0f, wf * 0.07f), 0.19f, 0.34f, 0.30f, 0.035f);
    }


    if (isS50) {
        // High atrium view: water reaches the second gallery; overhead cables disappear beneath it.
        const int galleryY = static_cast<int>(hf * 0.42f);
        im.rect(0, galleryY, w, galleryY + h / 55, 0.07f, 0.105f, 0.092f, 1.0f);
        const float rising = hf * (0.49f - 0.045f * tf);
        im.rect(0, static_cast<int>(rising), w, h, 0.012f, 0.075f, 0.068f, 0.62f);
        for (int c = 0; c < 8; ++c) {
            const float x = wf * (0.08f + 0.12f * static_cast<float>(c));
            const float sag = std::sin(tf * 2.0f + c) * hf * 0.006f;
            im.line(x, hf * 0.08f, x + wf * 0.055f, rising + sag,
                    std::max(1.0f, wf * 0.002f), 0.025f, 0.045f, 0.042f, 0.85f);
        }
        for (int k = 0; k < 14; ++k) {
            const float x = wf * (0.04f + 0.071f * static_cast<float>(k));
            im.line(x - wf * 0.025f, rising + h * 0.018f, x + wf * 0.025f,
                    rising + h * 0.018f, std::max(1.0f, h / 300.0f),
                    0.22f, 0.38f, 0.34f, 0.42f);
        }
    } else if (isS51) {
        // Service rail flexes under an unseen load; runoff and falling droplets carry the action.
        const float bend = std::sin(tf * 3.14159265f) * hf * 0.035f;
        const float railY = hf * 0.43f;
        const float x0 = wf * 0.08f;
        const float x1 = wf * 0.94f;
        im.line(x0, railY, wf * 0.52f, railY + bend, std::max(3.0f, hf * 0.012f),
                0.29f, 0.37f, 0.33f, 1.0f);
        im.line(wf * 0.52f, railY + bend, x1, railY, std::max(3.0f, hf * 0.012f),
                0.29f, 0.37f, 0.33f, 1.0f);
        im.line(x0, railY + h * 0.025f, x1, railY + h * 0.025f,
                std::max(1.0f, h / 180.0f), 0.09f, 0.15f, 0.13f, 0.9f);
        for (int k = 0; k < 9; ++k) {
            const float x = wf * (0.12f + 0.095f * static_cast<float>(k));
            const float q = (x - x0) / (x1 - x0);
            const float y = railY + bend * std::max(0.0f, 1.0f - std::fabs(q - 0.5f) * 2.0f);
            im.line(x, y + h * 0.012f, x, y + h * (0.05f + 0.04f * tf),
                    std::max(1.0f, h / 360.0f), 0.44f, 0.57f, 0.51f, 0.72f);
            const float dropY = y + h * (0.05f + 0.09f * tf) +
                                static_cast<float>((frameHash >> (k % 16)) & 15u);
            im.disc(x + std::sin(tf * 8.0f + k) * 2.0f, dropY,
                    std::max(1.0f, wf * 0.002f), 0.56f, 0.70f, 0.62f, 0.8f);
        }
        im.rect(0, static_cast<int>(waterLine), w, h, 0.012f, 0.066f, 0.061f, 0.90f);
        for (int k = 0; k < 7; ++k) {
            const float x = wf * (0.18f + 0.105f * static_cast<float>(k));
            const float r = hf * (0.018f + 0.012f * tf);
            im.line(x - r, waterLine + h * 0.015f, x + r, waterLine + h * 0.015f,
                    1.0f, 0.26f, 0.43f, 0.37f, 0.58f);
        }
    } else if (isS52 || isS53) {
        // Speaker grille, isolated against the pillar's dark teal shadow.
        const float cx = isS52 ? wf * 0.51f : wf * 0.63f;
        const float cy = hf * 0.49f;
        if (isS53) {
            im.rect(static_cast<int>(wf * 0.15f), 0, static_cast<int>(wf * 0.29f), h,
                    0.025f, 0.044f, 0.041f, 1.0f);
            im.line(wf * 0.29f, 0.0f, wf * 0.29f, hf, std::max(2.0f, wf * 0.009f),
                    0.48f, 0.10f, 0.075f, 0.55f);
        }
        im.rect(static_cast<int>(cx - wf * 0.19f), static_cast<int>(cy - hf * 0.24f),
                static_cast<int>(cx + wf * 0.19f), static_cast<int>(cy + hf * 0.24f),
                0.025f, 0.041f, 0.038f, 1.0f);
        const float phase = tf * 6.2831853f * 6.0f;
        const float pulse = isS52 ? 0.5f + 0.5f * std::sin(phase) : (1.0f - tf) * 0.5f;
        im.rect(static_cast<int>(cx - wf * 0.15f), static_cast<int>(cy - hf * 0.19f),
                static_cast<int>(cx + wf * 0.15f), static_cast<int>(cy + hf * 0.19f),
                0.07f, 0.055f, 0.052f, 1.0f);
        for (int k = 0; k < 13; ++k) {
            const float x = cx - wf * 0.125f + wf * 0.0208f * static_cast<float>(k);
            const float vibration = isS52 ? std::sin(phase * 3.0f + k) * hf * 0.003f
                                          : std::sin(phase * 3.0f + k) * hf * 0.003f * (1.0f - tf);
            im.line(x + vibration, cy - hf * 0.16f, x - vibration, cy + hf * 0.16f,
                    std::max(1.0f, wf * 0.003f), 0.17f + 0.55f * pulse,
                    0.07f + 0.08f * pulse, 0.06f, 0.95f);
        }
        im.rect(static_cast<int>(cx - wf * 0.17f), static_cast<int>(cy - hf * 0.21f),
                static_cast<int>(cx + wf * 0.17f), static_cast<int>(cy - hf * 0.20f),
                0.46f * pulse, 0.08f, 0.055f, 0.92f);
        if (isS53) {
            for (int k = 0; k < 18; ++k) {
                const float x = cx + wf * (static_cast<float>((k * 37) % 31) / 100.0f - 0.15f);
                const float y = cy + hf * (static_cast<float>((k * 19) % 39) / 100.0f - 0.19f);
                const float tremor = (1.0f - tf) * std::sin(tf * 18.0f + k) * hf * 0.003f;
                im.disc(x + tremor, y, std::max(1.0f, wf * 0.002f),
                        0.45f, 0.58f, 0.51f, 0.62f * (1.0f - 0.75f * tf));
            }
        }
    } else if (isS54) {
        // Taut, wet cable, parted strands, then a residual water ring in near-darkness.
        const float centerY = hf * 0.49f;
        const float pull = std::min(1.0f, tf * 1.8f);
        const float breakX = wf * 0.60f;
        const float red = tf < 0.57f ? (1.0f - tf / 0.57f) : 0.0f;
        im.line(wf * 0.06f, centerY, breakX - wf * 0.015f * pull, centerY - hf * 0.02f * pull,
                std::max(4.0f, hf * 0.025f), 0.035f, 0.055f, 0.052f, 1.0f);
        im.line(breakX + wf * 0.018f * pull, centerY - hf * 0.02f * pull,
                wf * 0.94f, centerY + hf * 0.015f * pull,
                std::max(4.0f, hf * 0.025f), 0.035f, 0.055f, 0.052f, 1.0f);
        for (int s = 0; s < 5; ++s) {
            const float offset = (static_cast<float>(s) - 2.0f) * hf * 0.006f;
            im.line(wf * 0.07f, centerY + offset, breakX - wf * 0.012f,
                    centerY + offset - hf * 0.02f * pull,
                    std::max(1.0f, hf * 0.0025f), 0.16f, 0.24f, 0.21f, 0.9f);
            im.line(breakX + wf * 0.02f, centerY + offset - hf * 0.02f * pull,
                    wf * 0.93f, centerY + offset,
                    std::max(1.0f, hf * 0.0025f), 0.16f, 0.24f, 0.21f, 0.9f);
        }
        for (int k = 0; k < 5; ++k) {
            const float x = breakX + wf * 0.02f * static_cast<float>(k - 2);
            im.line(x, centerY, x + wf * 0.01f * (k - 2), centerY + hf * (0.03f + 0.012f * k),
                    std::max(1.0f, hf * 0.002f), 0.43f, 0.58f, 0.51f, 0.75f * (1.0f - tf));
        }
        im.disc(breakX, centerY - hf * 0.02f * pull, wf * 0.10f,
                0.85f, 0.07f, 0.045f, 0.08f * red);
        if (tf > 0.72f) {
            const float radius = hf * (0.018f + 0.06f * (tf - 0.72f) / 0.28f);
            const float alpha = 0.6f * (1.0f - (tf - 0.72f) / 0.28f);
            im.line(breakX - radius, waterLine, breakX + radius, waterLine,
                    std::max(1.0f, h / 300.0f), 0.30f, 0.45f, 0.39f, alpha);
        }
        im.rect(0, static_cast<int>(waterLine), w, h, 0.008f, 0.035f, 0.033f, 0.60f);
    } else if (isS55) {
        // Still water reflects the lamps; their far-to-near extinction dims the reflection.
        im.rect(0, static_cast<int>(waterLine), w, h, 0.009f, 0.045f, 0.042f, 0.95f);
        for (int row = 0; row < 3; ++row) {
            for (int k = 0; k < 8; ++k) {
                const float position = static_cast<float>(k) / 7.0f;
                const float dyingFront = 1.0f - tf;
                const float intensity = std::clamp((position - dyingFront + 0.18f) * 5.5f, 0.0f, 1.0f);
                const float x = wf * (0.10f + 0.80f * position);
                const float y = waterLine + hf * (0.055f + 0.033f * static_cast<float>(row));
                const float reflection = intensity * (1.0f - 0.12f * static_cast<float>(row));
                im.line(x - wf * 0.018f, y, x + wf * 0.018f, y,
                        std::max(1.0f, h / 280.0f),
                        0.65f * reflection, 0.31f * reflection, 0.12f * reflection, 0.68f);
            }
        }
        im.rect(0, static_cast<int>(hf * 0.25f), w, static_cast<int>(hf * 0.53f),
                0.11f, 0.17f, 0.15f, 0.10f);
    }


    // Shot-wide water surface detail, fading completely in the still-water shot.
    if (!isS55) {
        const float rippleStrength = isS54 ? std::max(0.0f, 1.0f - tf) : 0.65f;
        for (int k = 0; k < 12; ++k) {
            const float x = wf * (0.06f + 0.078f * static_cast<float>(k));
            const float y = waterLine + hf * (0.025f + 0.008f * std::sin(tf * 5.0f + k));
            const float span = wf * (0.017f + 0.024f * rippleStrength);
            im.line(x - span, y, x + span, y, std::max(1.0f, h / 360.0f),
                    0.25f, 0.40f, 0.35f, 0.32f * rippleStrength);
        }
    }


    // Deterministic restrained grain and vignette.
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const uint32_t noiseBits = hashValue(frameHash ^
                (static_cast<uint32_t>(x) * 374761393u) ^
                (static_cast<uint32_t>(y) * 668265263u));
            const float noise = (static_cast<float>(noiseBits & 255u) / 255.0f - 0.5f) * 0.010f;
            const float edge = std::max(0.0f, std::fabs(static_cast<float>(x) / wf - 0.5f) - 0.31f);
            const float darken = edge * 0.055f;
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
