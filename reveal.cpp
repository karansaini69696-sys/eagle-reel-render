#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>


namespace {


struct Image {
    int w, h;
    unsigned char* pixels;


    void pixel(int x, int y, float r, float g, float b, float a = 1.0f) {
        if (x < 0 || x >= w || y < 0 || y >= h) return;
        a = std::clamp(a, 0.0f, 1.0f);
        const std::size_t p = (static_cast<std::size_t>(y) * w + x) * 3;
        pixels[p] = static_cast<unsigned char>(std::clamp(r * 255.0f, 0.0f, 255.0f) * a + pixels[p] * (1.0f - a));
        pixels[p + 1] = static_cast<unsigned char>(std::clamp(g * 255.0f, 0.0f, 255.0f) * a + pixels[p + 1] * (1.0f - a));
        pixels[p + 2] = static_cast<unsigned char>(std::clamp(b * 255.0f, 0.0f, 255.0f) * a + pixels[p + 2] * (1.0f - a));
    }


    void rect(int x0, int y0, int x1, int y1, float r, float g, float b, float a = 1.0f) {
        x0 = std::clamp(x0, 0, w); x1 = std::clamp(x1, 0, w);
        y0 = std::clamp(y0, 0, h); y1 = std::clamp(y1, 0, h);
        for (int y = y0; y < y1; ++y)
            for (int x = x0; x < x1; ++x) pixel(x, y, r, g, b, a);
    }


    void ellipse(float cx, float cy, float rx, float ry, float r, float g, float b, float a = 1.0f) {
        if (rx <= 0 || ry <= 0) return;
        const int x0 = std::max(0, static_cast<int>(cx - rx - 1));
        const int x1 = std::min(w, static_cast<int>(cx + rx + 2));
        const int y0 = std::max(0, static_cast<int>(cy - ry - 1));
        const int y1 = std::min(h, static_cast<int>(cy + ry + 2));
        const float irx = 1.0f / (rx * rx), iry = 1.0f / (ry * ry);
        for (int y = y0; y < y1; ++y)
            for (int x = x0; x < x1; ++x) {
                const float dx = x - cx, dy = y - cy;
                if (dx * dx * irx + dy * dy * iry <= 1.0f) pixel(x, y, r, g, b, a);
            }
    }


    void line(float x0, float y0, float x1, float y1, float thickness,
              float r, float g, float b, float a = 1.0f) {
        const float dx = x1 - x0, dy = y1 - y0;
        const int steps = std::max(1, static_cast<int>(std::max(std::fabs(dx), std::fabs(dy))));
        const float radius = std::max(0.5f, thickness * 0.5f);
        for (int i = 0; i <= steps; ++i) {
            const float q = static_cast<float>(i) / steps;
            ellipse(x0 + dx * q, y0 + dy * q, radius, radius, r, g, b, a);
        }
    }
};


struct Shot {
    const char* name;
    int frames;
};


constexpr Shot shots[] = {
    {"S28", 120}, {"S29", 72}, {"S30", 72}, {"S31", 84}, {"S32", 72},
    {"S33", 120}, {"S34", 84}, {"S35", 72}, {"S36", 72}, {"S37", 120}
};


bool parseInt(const char* s, int& out, int minimum) {
    if (!s || !*s) return false;
    char* end = nullptr;
    const long v = std::strtol(s, &end, 10);
    if (!end || *end || v < minimum || v > std::numeric_limits<int>::max()) return false;
    out = static_cast<int>(v);
    return true;
}


void render(Image& im, const char* shot, float t, int frameIndex, int shotFrames) {
    const int w = im.w, h = im.h;
    const float wf = static_cast<float>(w), hf = static_cast<float>(h);
    const float pulse = 0.5f + 0.5f * std::sin(t * 6.2831853f * 2.0f);
    const float drift = std::sin(t * 6.2831853f);


    // Teal-black base, with a restrained vignette and faint fog.
    for (int y = 0; y < h; ++y) {
        const float yn = static_cast<float>(y) / std::max(1, h - 1);
        for (int x = 0; x < w; ++x) {
            const float xn = static_cast<float>(x) / std::max(1, w - 1);
            const float edge = std::max(std::fabs(xn - 0.5f) * 1.25f, std::fabs(yn - 0.48f));
            const float fog = 0.012f * std::max(0.0f, 1.0f - std::fabs(yn - 0.42f) * 2.4f);
            const float shade = 0.050f + fog - edge * 0.018f;
            im.pixel(x, y, shade * 0.55f, shade * 0.95f, shade * 0.88f);
        }
    }


    const int waterY = static_cast<int>(hf * 0.70f);
    im.rect(0, waterY, w, h, 0.012f, 0.065f, 0.061f, 0.76f);


    // Distant station architecture and hazy amber lamps.
    im.rect(0, static_cast<int>(hf * 0.12f), w, static_cast<int>(hf * 0.17f), 0.055f, 0.095f, 0.085f, 0.9f);
    for (int k = 0; k < 4; ++k) {
        const float lx = wf * (0.12f + 0.25f * k);
        const float ly = hf * (0.16f + (k % 2) * 0.025f);
        im.ellipse(lx, ly, wf * 0.045f, hf * 0.07f, 0.85f, 0.36f, 0.08f, 0.055f);
        im.ellipse(lx, ly, wf * 0.009f, hf * 0.012f, 0.95f, 0.55f, 0.20f, 0.95f);
    }


    // Light shafts, softly blended.
    for (int s = 0; s < 3; ++s) {
        const float top = wf * (0.18f + 0.30f * s);
        const float bottom = top + wf * 0.12f;
        for (int y = static_cast<int>(hf * 0.20f); y < waterY; ++y) {
            const float q = (static_cast<float>(y) - hf * 0.20f) / std::max(1.0f, hf * 0.50f);
            const float cx = top + (bottom - top) * q + drift * wf * 0.008f;
            const float half = wf * (0.006f + 0.025f * q);
            im.line(cx - half, static_cast<float>(y), cx + half, static_cast<float>(y),
                    std::max(1.0f, wf * 0.05f), 0.22f, 0.42f, 0.38f, 0.012f);
        }
    }


    auto rack = [&](int x0, int y0, int x1, int y1, int rows) {
        im.rect(x0, y0, x1, y1, 0.018f, 0.030f, 0.029f, 1.0f);
        im.rect(x0, y0, x1, y0 + std::max(2, h / 180), 0.12f, 0.17f, 0.15f, 0.9f);
        im.rect(x0, y0, x0 + std::max(2, w / 240), y1, 0.09f, 0.13f, 0.12f, 1.0f);
        for (int row = 0; row < rows; ++row) {
            const int yy = y0 + (row + 1) * (y1 - y0) / (rows + 1);
            im.rect(x0 + 2, yy, x1 - 2, yy + std::max(1, h / 150), 0.08f, 0.11f, 0.10f, 0.8f);
            const int count = 3;
            for (int q = 0; q < count; ++q) {
                const int xx = x0 + (x1 - x0) * (q + 1) / (count + 1);
                const float breathe = 0.62f + 0.38f * std::sin(t * 6.2831853f * 1.5f + row * 0.7f + q);
                im.ellipse(static_cast<float>(xx), static_cast<float>(yy - h / 100),
                           std::max(1.2f, wf * 0.0028f), std::max(1.2f, hf * 0.0045f),
                           q == 1 ? 0.70f * breathe : 0.16f * breathe,
                           q == 1 ? 0.10f * breathe : 0.62f * breathe,
                           q == 1 ? 0.06f : 0.31f * breathe, 1.0f);
            }
        }
        im.rect(x1 - std::max(2, w / 240), y0, x1, y1, 0.07f, 0.10f, 0.09f, 1.0f);
    };


    const bool wide = std::strcmp(shot, "S28") == 0 || std::strcmp(shot, "S36") == 0;
    if (wide || std::strcmp(shot, "S37") == 0) {
        const float move = wide ? (std::strcmp(shot, "S28") == 0 ? t : 1.0f - t) : 0.0f;
        const int baseY = static_cast<int>(hf * (0.24f + move * 0.08f));
        const int rw = std::max(12, w / 12);
        for (int n = 0; n < 5; ++n) {
            int x = static_cast<int>(wf * (0.05f + 0.19f * n));
            rack(x, baseY + (n % 2) * h / 40, x + rw, static_cast<int>(hf * 0.78f), 8);
            im.rect(x + 2, waterY + 2, x + rw - 2, std::min(h, waterY + h / 55),
                    0.12f, 0.25f, 0.22f, 0.25f);
        }
    } else if (std::strcmp(shot, "S30") == 0 || std::strcmp(shot, "S32") == 0 ||
               std::strcmp(shot, "S36") == 0) {
        // Console casing and luminous screen.
        const int x0 = static_cast<int>(wf * 0.22f), x1 = static_cast<int>(wf * 0.80f);
        const int y0 = static_cast<int>(hf * 0.18f), y1 = static_cast<int>(hf * 0.66f);
        im.rect(x0 - w / 40, y0 - h / 35, x1 + w / 40, y1 + h / 16, 0.025f, 0.043f, 0.040f, 1.0f);
        im.rect(x0, y0, x1, y1, 0.012f, 0.035f, 0.035f, 1.0f);
        const int cy = (y0 + y1) / 2;
        if (std::strcmp(shot, "S32") != 0) {
            const int amp = std::max(4, h / 12);
            for (int x = x0 + 3; x < x1 - 3; ++x) {
                const float u = static_cast<float>(x - x0) / std::max(1, x1 - x0);
                const float phase = u * 6.2831853f * 2.0f;
                const float signal = std::sin(phase) * (0.45f + 0.55f * std::pow(std::max(0.0f, std::sin(phase * 0.5f)), 8.0f));
                const float yy = cy - signal * amp;
                im.line(static_cast<float>(x), yy, static_cast<float>(x + 1), yy,
                        std::max(1.0f, h / 250.0f), 0.57f, 0.86f, 0.78f, 0.95f);
            }
        } else {
            for (int r = 0; r < 6; ++r) {
                const int yy = y0 + h / 10 + r * h / 22;
                const int gx = x0 + w / 14 + (r % 2) * w / 20;
                im.rect(gx, yy, gx + w / 20, yy + h / 140, 0.68f, 0.82f, 0.75f, 0.85f);
            }
        }
        if (std::strcmp(shot, "S36") == 0) {
            const int rising = static_cast<int>(hf * (0.30f + 0.37f * t));
            im.rect(0, rising, w, h, 0.01f, 0.07f, 0.065f, 0.54f);
        }
    } else if (std::strcmp(shot, "S31") == 0) {
        // Abstract seven-segment counter blocks; only their changing pattern matters.
        im.rect(w / 10, h / 5, 9 * w / 10, 4 * h / 5, 0.012f, 0.025f, 0.025f, 1.0f);
        const int digits = 5, dw = w / 9, dh = h / 2;
        const int gap = std::max(2, w / 45);
        const int seg = std::max(2, h / 45);
        const int value = (frameIndex * 137) % 100000;
        for (int d = 0; d < digits; ++d) {
            const int n = (value / static_cast<int>(std::pow(10, digits - d - 1))) % 10;
            const int x = w / 2 - (digits * (dw + gap) - gap) / 2 + d * (dw + gap);
            const int y = h / 2 - dh / 2;
            const bool on[10][7] = {
                {1,1,1,1,1,1,0}, {0,1,1,0,0,0,0}, {1,1,0,1,1,0,1}, {1,1,1,1,0,0,1},
                {0,1,1,0,0,1,1}, {1,0,1,1,0,1,1}, {1,0,1,1,1,1,1}, {1,1,1,0,0,0,0},
                {1,1,1,1,1,1,1}, {1,1,1,1,0,1,1}
            };
            const int mid = y + dh / 2;
            const int x1 = x + dw - seg;
            const float glow = (frameIndex > shotFrames * 3 / 4 && d == digits - 1 && value % 7 == 0) ? 0.15f : 0.95f;
            if (on[n][0]) im.rect(x + seg, y, x1, y + seg, 0.65f * glow, 0.90f * glow, 0.78f * glow);
            if (on[n][1]) im.rect(x1, y + seg, x1 + seg, mid - seg / 2, 0.65f * glow, 0.90f * glow, 0.78f * glow);
            if (on[n][2]) im.rect(x1, mid + seg / 2, x1 + seg, y + dh - seg, 0.65f * glow, 0.90f * glow, 0.78f * glow);
            if (on[n][3]) im.rect(x + seg, y + dh - seg, x1, y + dh, 0.65f * glow, 0.90f * glow, 0.78f * glow);
            if (on[n][4]) im.rect(x, mid + seg / 2, x + seg, y + dh - seg, 0.65f * glow, 0.90f * glow, 0.78f * glow);
            if (on[n][5]) im.rect(x, y + seg, x + seg, mid - seg / 2, 0.65f * glow, 0.90f * glow, 0.78f * glow);
            if (on[n][6]) im.rect(x + seg, mid - seg / 2, x1, mid + seg / 2, 0.65f * glow, 0.90f * glow, 0.78f * glow);
        }
    } else if (std::strcmp(shot, "S29") == 0 || std::strcmp(shot, "S32") == 0) {
        // Two distant, faceless silhouettes in reflected glass.
        const float cx = wf * 0.51f, head = hf * 0.34f;
        im.ellipse(cx, head, wf * 0.055f, hf * 0.11f, 0.012f, 0.020f, 0.019f, 0.95f);
        im.ellipse(cx, hf * 0.63f, wf * 0.14f, hf * 0.22f, 0.012f, 0.020f, 0.019f, 0.95f);
        const float offset = wf * (0.018f + 0.012f * std::sin(t * 6.2831853f));
        im.ellipse(cx + offset, head + hf * 0.018f, wf * 0.052f, hf * 0.105f, 0.03f, 0.045f, 0.041f, 0.72f);
        im.ellipse(cx + offset, hf * 0.65f, wf * 0.13f, hf * 0.20f, 0.03f, 0.045f, 0.041f, 0.72f);
        im.line(wf * 0.10f, hf * 0.13f, wf * 0.90f, hf * 0.13f, h / 180.0f, 0.28f, 0.38f, 0.34f, 0.45f);
    } else if (std::strcmp(shot, "S33") == 0 || std::strcmp(shot, "S34") == 0 ||
               std::strcmp(shot, "S37") == 0) {
        const float cx = wf * (std::strcmp(shot, "S37") == 0 ? 0.64f : 0.50f);
        const float settle = (std::strcmp(shot, "S34") == 0) ? t * hf * 0.025f : 0.0f;
        const float headY = hf * (std::strcmp(shot, "S33") == 0 ? 0.24f : 0.30f);
        im.ellipse(cx, headY, wf * 0.045f, hf * 0.09f, 0.012f, 0.020f, 0.019f, 1.0f);
        im.ellipse(cx, hf * 0.53f + settle, wf * 0.14f, hf * 0.24f,
                   0.014f, 0.024f, 0.023f, 1.0f);
        im.rect(static_cast<int>(cx - wf * 0.19f), static_cast<int>(hf * 0.48f + settle),
                static_cast<int>(cx + wf * 0.19f), h,
                0.014f, 0.024f, 0.023f, 1.0f);
        if (std::strcmp(shot, "S33") == 0) {
            const int rise = static_cast<int>(hf * (0.60f - 0.31f * t));
            im.rect(0, rise, w, h, 0.012f, 0.074f, 0.068f, 0.66f);
            im.ellipse(cx, rise, wf * 0.24f, hf * 0.018f, 0.13f, 0.24f, 0.21f, 0.32f);
        }
        if (std::strcmp(shot, "S37") == 0) {
            const int sx = static_cast<int>(wf * (0.18f + 0.03f * std::sin(t * 6.2831853f)));
            im.rect(sx, static_cast<int>(hf * 0.28f), sx + w / 5, static_cast<int>(hf * 0.76f),
                    0.025f, 0.041f, 0.038f, 1.0f);
            for (int q = 0; q < 9; ++q)
                im.line(sx + w / 40, hf * (0.32f + q * 0.045f), sx + w / 5 - w / 40,
                        hf * (0.32f + q * 0.045f), std::max(1.0f, h / 240.0f),
                        0.16f, 0.22f, 0.20f, 0.72f);
        }
    } else if (std::strcmp(shot, "S35") == 0) {
        // Close water texture with a pale submerged band-like shape, not an object detail.
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const float wave = std::sin(x * 0.028f + y * 0.018f + t * 9.0f) +
                                   0.45f * std::sin(x * 0.011f - y * 0.037f - t * 5.0f);
                if (wave > 1.0f)
                    im.pixel(x, y, 0.22f, 0.38f, 0.34f, 0.34f);
            }
        const float cx = wf * (0.50f + 0.035f * drift), cy = hf * (0.52f + 0.02f * pulse);
        im.ellipse(cx, cy, wf * 0.20f, hf * 0.055f, 0.62f, 0.72f, 0.63f, 0.58f);
        im.ellipse(cx, cy, wf * 0.15f, hf * 0.025f, 0.025f, 0.09f, 0.08f, 0.6f);
    }


    // Water ripples and sparse floating glints.
    for (int k = 0; k < 12; ++k) {
        const float x = wf * (0.08f + 0.077f * k) + std::sin(t * 5.0f + k) * wf * 0.008f;
        const float y = hf * (0.75f + 0.018f * std::sin(k * 2.1f + t * 4.0f));
        im.line(x - wf * 0.025f, y, x + wf * 0.025f, y, std::max(1.0f, h / 360.0f),
                0.26f, 0.39f, 0.34f, 0.28f);
    }


    // Fine graphic-novel grain and dark edge ink, deterministic per pixel/frame.
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const unsigned int hash = static_cast<unsigned int>(x * 374761393u + y * 668265263u + frameIndex * 2246822519u);
            const float noise = static_cast<float>((hash ^ (hash >> 13)) & 255u) / 255.0f;
            const float vignette = std::max(0.0f, (std::fabs(x / wf - 0.5f) - 0.30f) * 0.10f);
            const std::size_t p = (static_cast<std::size_t>(y) * w + x) * 3;
            const float n = (noise - 0.5f) * 0.012f - vignette;
            for (int c = 0; c < 3; ++c)
                im.pixels[p + c] = static_cast<unsigned char>(std::clamp(im.pixels[p + c] / 255.0f + n, 0.0f, 1.0f) * 255.0f);
        }
    }
}


} // namespace


int main(int argc, char** argv) {
    if (argc != 7) {
        std::fprintf(stderr, "usage: render SHOT WIDTH HEIGHT TOTAL_FRAMES FIRST_FRAME FRAME_COUNT\n");
        return 2;
    }


    const Shot* selected = nullptr;
    for (const Shot& s : shots) {
        if (std::strcmp(argv[1], s.name) == 0) {
            selected = &s;
            break;
        }
    }


    int width = 0, height = 0, total = 0, first = 0, count = 0;
    if (!selected || !parseInt(argv[2], width, 1) || !parseInt(argv[3], height, 1) ||
        !parseInt(argv[4], total, 1) || !parseInt(argv[5], first, 0) || !parseInt(argv[6], count, 1) ||
        total < 2 || first < 0 || count < 1 ||
        static_cast<long long>(first) + count > total ||
        static_cast<long long>(width) * height > std::numeric_limits<std::size_t>::max() / 3) {
        std::fprintf(stderr, "invalid shot or arguments\n");
        return 2;
    }


    const std::size_t bytes = static_cast<std::size_t>(width) * height * 3;
    auto* buffer = new (std::nothrow) unsigned char[bytes];
    if (!buffer) {
        std::fprintf(stderr, "frame buffer allocation failed\n");
        return 2;
    }


    Image image{width, height, buffer};
    for (int i = first; i < first + count; ++i) {
        std::memset(buffer, 0, bytes);
        const float t = std::clamp(static_cast<float>(i) / static_cast<float>(total - 1), 0.0f, 1.0f);
        render(image, selected->name, t, i, selected->frames);
        if (std::fwrite(buffer, 1, bytes, stdout) != bytes) {
            std::fprintf(stderr, "failed writing frame\n");
            delete[] buffer;
            return 2;
        }
    }
    delete[] buffer;
    return 0;
}