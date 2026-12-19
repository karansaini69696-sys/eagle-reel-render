#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>


namespace {


struct Color {
    float r, g, b;
};


struct Renderer {
    int w, h;
    unsigned char* pixels;
    const char* shot;
    double t;
    int frame;
    bool flash;


    static float clamp01(float x) {
        return std::clamp(x, 0.0f, 1.0f);
    }


    static std::uint32_t hash(int x, int y, int f) {
        std::uint32_t n = static_cast<std::uint32_t>(x) * 0x9e3779b9u;
        n ^= static_cast<std::uint32_t>(y) * 0x85ebca6bu;
        n ^= static_cast<std::uint32_t>(f) * 0xc2b2ae35u;
        n ^= n >> 16;
        n *= 0x7feb352du;
        n ^= n >> 15;
        n *= 0x846ca68bu;
        return n ^ (n >> 16);
    }


    float noise(int x, int y) const {
        return static_cast<float>(hash(x, y, frame) & 65535u) / 65535.0f;
    }


    void blend(int x, int y, Color c, float a) {
        if (x < 0 || x >= w || y < 0 || y >= h || a <= 0.0f) return;
        a = clamp01(a);
        const std::size_t p = (static_cast<std::size_t>(y) * w + x) * 3;
        pixels[p] = static_cast<unsigned char>(clamp01(c.r) * a * 255.0f +
                                               pixels[p] * (1.0f - a));
        pixels[p + 1] = static_cast<unsigned char>(clamp01(c.g) * a * 255.0f +
                                                   pixels[p + 1] * (1.0f - a));
        pixels[p + 2] = static_cast<unsigned char>(clamp01(c.b) * a * 255.0f +
                                                   pixels[p + 2] * (1.0f - a));
    }


    void rect(float x0, float y0, float x1, float y1, Color c, float a = 1.0f) {
        const int xa = std::max(0, static_cast<int>(std::floor(x0 * w)));
        const int xb = std::min(w, static_cast<int>(std::ceil(x1 * w)));
        const int ya = std::max(0, static_cast<int>(std::floor(y0 * h)));
        const int yb = std::min(h, static_cast<int>(std::ceil(y1 * h)));
        for (int y = ya; y < yb; ++y)
            for (int x = xa; x < xb; ++x) blend(x, y, c, a);
    }


    void line(float x0, float y0, float x1, float y1, float thickness,
              Color c, float a = 1.0f) {
        const float dx = (x1 - x0) * w;
        const float dy = (y1 - y0) * h;
        const int steps = std::max(1, static_cast<int>(std::max(std::abs(dx), std::abs(dy))));
        const int radius = std::max(1, static_cast<int>(thickness * std::min(w, h)));
        for (int i = 0; i <= steps; ++i) {
            const float q = static_cast<float>(i) / steps;
            const int cx = static_cast<int>((x0 + (x1 - x0) * q) * w);
            const int cy = static_cast<int>((y0 + (y1 - y0) * q) * h);
            for (int oy = -radius; oy <= radius; ++oy)
                for (int ox = -radius; ox <= radius; ++ox)
                    if (ox * ox + oy * oy <= radius * radius)
                        blend(cx + ox, cy + oy, c, a);
        }
    }


    bool is(const char* name) const { return std::strcmp(shot, name) == 0; }


    void render() {
        const float phase = static_cast<float>(t);
        const float shake = is("S38") ? 0.006f * std::sin(phase * 91.0f) : 0.0f;
        const float waterline = 0.60f - 0.32f * phase;
        const float pulse = flash ? 0.18f : 0.0f;


        // Teal-black ambient, with a restrained lifted floor so the image
        // remains readable even between flashes.
        for (int y = 0; y < h; ++y) {
            const float yf = static_cast<float>(y) / h;
            for (int x = 0; x < w; ++x) {
                const float xf = static_cast<float>(x) / w;
                const float vignette = 1.0f - 0.42f *
                    ((xf - 0.5f) * (xf - 0.5f) + (yf - 0.48f) * (yf - 0.48f));
                const float n = noise(x / 9, y / 9) * 0.012f;
                const float lift = 0.038f + pulse + n;
                const std::size_t p = (static_cast<std::size_t>(y) * w + x) * 3;
                pixels[p] = static_cast<unsigned char>(std::clamp((lift * 0.36f) * vignette, 0.0f, 1.0f) * 255);
                pixels[p + 1] = static_cast<unsigned char>(std::clamp((lift * 0.85f) * vignette, 0.0f, 1.0f) * 255);
                pixels[p + 2] = static_cast<unsigned char>(std::clamp((lift * 0.78f) * vignette, 0.0f, 1.0f) * 255);
            }
        }


        // Tunnel walls and ceiling.
        const float sx = shake;
        rect(0.0f, 0.0f, 1.0f, 0.12f, {0.035f, 0.085f, 0.08f});
        rect(0.0f, 0.12f, 0.08f, 0.78f, {0.025f, 0.075f, 0.072f});
        rect(0.92f, 0.12f, 1.0f, 0.78f, {0.025f, 0.075f, 0.072f});
        for (int k = 0; k < 7; ++k) {
            const float x = k / 7.0f;
            line(x, 0.12f, x + 0.10f, 0.78f, 0.002f, {0.10f, 0.18f, 0.16f}, 0.46f);
        }
        line(0.08f, 0.38f, 0.92f, 0.38f, 0.002f, {0.10f, 0.16f, 0.14f}, 0.55f);


        // Shot-specific architecture and water action.
        if (is("S39")) {
            rect(0.39f, 0.02f, 0.63f, 0.14f, {0.01f, 0.025f, 0.024f});
            line(0.39f, 0.14f, 0.34f, 0.22f, 0.004f, {0.45f, 0.48f, 0.36f});
            line(0.63f, 0.14f, 0.67f, 0.22f, 0.004f, {0.45f, 0.48f, 0.36f});
            rect(0.43f, 0.15f, 0.59f, 0.75f, {0.30f, 0.60f, 0.55f}, 0.46f);
            for (int k = 0; k < 13; ++k) {
                const float x = 0.42f + k * 0.014f + 0.006f * std::sin(phase * 25 + k);
                line(x, 0.16f, x + 0.02f, 0.75f, 0.003f,
                     (k % 3 == 0) ? Color{0.70f, 0.80f, 0.70f} : Color{0.16f, 0.42f, 0.39f},
                     0.62f);
            }
        }


        if (is("S42")) {
            rect(0.25f, 0.03f, 0.75f, 0.96f, {0.012f, 0.035f, 0.035f}, 0.82f);
            for (int k = 0; k < 10; ++k) {
                const float y = 0.17f + k * 0.078f;
                line(0.28f, y, 0.72f, y, 0.004f, {0.32f, 0.43f, 0.38f}, 0.9f);
            }
            rect(0.43f, 0.01f, 0.61f, 0.96f, {0.22f, 0.52f, 0.47f}, 0.56f);
            for (int k = 0; k < 11; ++k)
                line(0.44f + k * 0.015f, 0.02f, 0.42f + k * 0.018f, 0.96f,
                     0.003f, {0.66f, 0.78f, 0.69f}, 0.46f);
        }


        if (is("S46")) {
            const float edge = 0.52f + 0.34f * phase;
            rect(edge, 0.12f, edge + 0.25f, 0.76f, {0.015f, 0.045f, 0.043f}, 0.98f);
            line(edge, 0.12f, edge, 0.76f, 0.006f, {0.38f, 0.45f, 0.39f});
            const float gap = 0.40f - 0.28f * phase;
            rect(edge - gap, 0.48f, edge, 0.48f + gap, {0.70f, 0.91f, 0.78f}, 0.96f);
            line(edge - gap, 0.48f, edge, 0.48f, 0.012f, {0.88f, 0.98f, 0.84f});
        }


        if (is("S40") || is("S41") || is("S47") || is("S48") || is("S49") || is("S44")) {
            // Distant figure-like shadow only; never rendered with bodily detail.
            const float cx = 0.50f + 0.10f * std::sin(phase * 5.0f);
            const float cy = is("S49") ? 0.60f : 0.50f;
            rect(cx - 0.045f, cy - 0.18f, cx + 0.045f, cy + 0.18f,
                 {0.008f, 0.018f, 0.018f}, 0.76f);
            if (is("S49")) {
                line(cx - 0.08f, 0.73f, cx + 0.07f, 0.66f, 0.018f, {0.008f, 0.018f, 0.018f});
            }
        }


        if (is("S43")) {
            line(0.24f, 0.53f, 0.76f, 0.53f, 0.012f, {0.45f, 0.52f, 0.43f});
            const float snap = phase > 0.55f ? 0.10f : 0.0f;
            line(0.24f, 0.53f, 0.49f - snap, 0.53f - snap, 0.013f, {0.60f, 0.63f, 0.49f});
            line(0.51f + snap, 0.53f + snap, 0.76f, 0.53f, 0.013f, {0.60f, 0.63f, 0.49f});
        }


        // Rising/surging water, with moving graphic-ink wave bands.
        float wl = waterline + 0.025f * std::sin(phase * 18.0f) + sx;
        if (is("S41") || is("S47")) wl = 0.0f;
        if (is("S48")) wl = 0.51f + 0.012f * std::sin(phase * 34.0f);
        rect(0.0f, wl, 1.0f, 1.0f, {0.018f, 0.13f, 0.12f}, 0.96f);
        for (int k = 0; k < 6; ++k) {
            const float y = wl + 0.025f + k * 0.055f;
            const float wobble = 0.018f * std::sin(phase * 24.0f + k);
            line(0.0f, y, 0.40f + wobble, y - 0.015f, 0.003f,
                 {0.18f, 0.38f, 0.32f}, 0.48f);
            line(0.55f + wobble, y + 0.005f, 1.0f, y - 0.004f, 0.003f,
                 {0.18f, 0.38f, 0.32f}, 0.48f);
        }


        if (is("S38")) {
            rect(0, 0, 1, 1, {0.60f, 0.015f, 0.012f}, 0.22f + 0.12f * flash);
            rect(0.0f, 0.72f, 0.34f + 0.40f * phase, 0.94f, {0.06f, 0.32f, 0.27f}, 0.7f);
            rect(0.66f - 0.40f * phase, 0.72f, 1.0f, 0.94f, {0.06f, 0.32f, 0.27f}, 0.7f);
        }


        if (is("S40")) {
            const float r = 0.08f + 0.20f * phase;
            for (int k = 0; k < 5; ++k)
                line(0.48f - r, 0.56f + k * 0.018f, 0.52f + r, 0.56f + k * 0.018f,
                     0.003f, {0.50f, 0.80f, 0.72f}, 0.65f);
            line(0.72f - phase * 0.8f, 0.44f, 0.96f - phase * 0.9f, 0.23f,
                 0.009f, {0.88f, 0.94f, 0.68f}, 0.85f);
        }


        if (is("S41") || is("S47")) {
            for (int k = 0; k < 90; ++k) {
                const float x = std::fmod(k * 0.618f + phase * 0.27f, 1.0f);
                const float y = std::fmod(k * 0.347f + phase * 0.49f, 1.0f);
                const int px = static_cast<int>(x * w), py = static_cast<int>(y * h);
                blend(px, py, {0.68f, 0.82f, 0.75f}, 0.32f);
            }
            line(0.16f, 0.68f, 0.29f, 0.62f, 0.006f, {0.76f, 0.84f, 0.68f}, 0.65f);
            line(0.29f, 0.62f, 0.38f, 0.70f, 0.006f, {0.76f, 0.84f, 0.68f}, 0.65f);
        }


        if (is("S44") || is("S49")) {
            for (int k = 0; k < 9; ++k) {
                const float x = 0.34f + k * 0.04f;
                line(x, 0.15f + 0.02f * std::sin(phase * 8 + k), x + 0.02f, 0.70f,
                     0.002f, {0.53f, 0.76f, 0.64f}, 0.6f);
            }
        }


        if (is("S45")) {
            const float beam = std::fmod(phase * 2.4f, 1.0f);
            rect(beam - 0.08f, 0.10f, beam + 0.08f, 0.90f, {0.70f, 0.83f, 0.70f}, 0.65f);
            rect(0.0f, 0.0f, 1.0f, 0.10f, {0.35f, 0.42f, 0.34f}, 0.8f);
        }


        if (is("S48")) {
            rect(0.0f, 0.0f, 1.0f, 0.20f, {0.006f, 0.018f, 0.018f}, 0.94f);
            for (int k = 0; k < 5; ++k) {
                const float q = std::fmod(phase * 3.0f + k * 0.21f, 1.0f);
                line(0.42f - q * 0.10f, 0.51f + q * 0.03f,
                     0.58f + q * 0.10f, 0.51f + q * 0.03f,
                     0.002f, {0.66f, 0.86f, 0.75f}, 0.7f);
            }
        }


        // Sodium fixtures, atmospheric light shafts, and particulate glints.
        rect(0.13f, 0.16f, 0.25f, 0.19f, {0.82f, 0.42f, 0.12f}, 0.85f);
        rect(0.75f, 0.16f, 0.87f, 0.19f, {0.78f, 0.34f, 0.10f}, 0.74f);
        line(0.19f, 0.19f, 0.36f, 0.64f, 0.004f, {0.35f, 0.48f, 0.32f}, 0.18f);
        line(0.81f, 0.19f, 0.62f, 0.64f, 0.004f, {0.35f, 0.48f, 0.32f}, 0.18f);


        // Strobe pulses are separated in time; the broad wash makes them legible.
        if (is("S45")) {
            const int beat = static_cast<int>(phase * 10.0);
            if (beat % 2 == 0)
                rect(0, 0, 1, 1, {0.72f, 0.86f, 0.78f}, 0.36f);
        }
        if (is("S38") && flash)
            rect(0, 0, 1, 1, {0.72f, 0.018f, 0.015f}, 0.34f);


        for (int k = 0; k < 95; ++k) {
            const float x = std::fmod(k * 0.371f + phase * (0.11f + (k % 5) * 0.025f), 1.0f);
            const float y = std::fmod(k * 0.619f + phase * 0.21f, 1.0f);
            const int px = static_cast<int>(x * w);
            const int py = static_cast<int>(y * h);
            blend(px, py, {0.58f, 0.76f, 0.67f}, 0.10f + 0.22f * noise(k, frame % 97));
        }
    }
};


bool parseInt(const char* s, int& out) {
    if (!s || !*s) return false;
    char* end = nullptr;
    const long v = std::strtol(s, &end, 10);
    if (*end != '\0' || v < std::numeric_limits<int>::min() ||
        v > std::numeric_limits<int>::max()) return false;
    out = static_cast<int>(v);
    return true;
}


} // namespace


int main(int argc, char** argv) {
    if (argc != 7) {
        std::fprintf(stderr, "usage: render SHOT WIDTH HEIGHT TOTAL_FRAMES FIRST_FRAME FRAME_COUNT\n");
        return 2;
    }


    const char* shot = argv[1];
    const char* names[] = {"S38","S39","S40","S41","S42","S43",
                           "S44","S45","S46","S47","S48","S49"};
    bool validShot = false;
    for (const char* name : names)
        if (std::strcmp(shot, name) == 0) validShot = true;


    int w, h, total, first, count;
    if (!validShot || !parseInt(argv[2], w) || !parseInt(argv[3], h) ||
        !parseInt(argv[4], total) || !parseInt(argv[5], first) ||
        !parseInt(argv[6], count) || w <= 0 || h <= 0 || total <= 1 ||
        first < 0 || count < 0 || first > total || count > total - first ||
        static_cast<std::size_t>(w) >
            std::numeric_limits<std::size_t>::max() / static_cast<std::size_t>(h) / 3) {
        std::fprintf(stderr, "invalid shot or arguments\n");
        return 2;
    }


    const std::size_t bytes = static_cast<std::size_t>(w) * h * 3;
    unsigned char* pixels = new (std::nothrow) unsigned char[bytes];
    if (!pixels) {
        std::fprintf(stderr, "could not allocate frame buffer\n");
        return 2;
    }


    const int shotFrames =
        (std::strcmp(shot, "S40") == 0 || std::strcmp(shot, "S43") == 0 ||
         std::strcmp(shot, "S45") == 0 || std::strcmp(shot, "S47") == 0) ? 72 :
        (std::strcmp(shot, "S41") == 0 || std::strcmp(shot, "S46") == 0 ||
         std::strcmp(shot, "S48") == 0) ? 84 :
        (std::strcmp(shot, "S49") == 0) ? 96 :
        (std::strcmp(shot, "S44") == 0) ? 108 : 96;
    (void)shotFrames;


    for (int i = first; i < first + count; ++i) {
        const double t = std::clamp(static_cast<double>(i) / (total - 1), 0.0, 1.0);
        const bool flash = (i % 11 == 0) || (i % 17 == 0);
        Renderer r{w, h, pixels, shot, t, i, flash};
        r.render();
        if (std::fwrite(pixels, 1, bytes, stdout) != bytes) {
            std::fprintf(stderr, "stdout write failed\n");
            delete[] pixels;
            return 2;
        }
    }


    delete[] pixels;
    return 0;
}