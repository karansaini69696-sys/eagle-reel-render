#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string_view>
#include <vector>


namespace {
constexpr double PI = 3.14159265358979323846;


struct Image {
    int w, h;
    std::vector<unsigned char> p;


    Image(int width, int height)
        : w(width), h(height), p(static_cast<std::size_t>(width) * height * 3) {}


    void pixel(int x, int y, double r, double g, double b) {
        if (x < 0 || y < 0 || x >= w || y >= h) return;
        const std::size_t k = (static_cast<std::size_t>(y) * w + x) * 3;
        p[k]     = static_cast<unsigned char>(std::clamp(r, 0.0, 1.0) * 255.0);
        p[k + 1] = static_cast<unsigned char>(std::clamp(g, 0.0, 1.0) * 255.0);
        p[k + 2] = static_cast<unsigned char>(std::clamp(b, 0.0, 1.0) * 255.0);
    }


    void rect(double x0, double y0, double x1, double y1,
              double r, double g, double b) {
        int ax = std::max(0, static_cast<int>(std::floor(std::min(x0, x1))));
        int bx = std::min(w, static_cast<int>(std::ceil(std::max(x0, x1))));
        int ay = std::max(0, static_cast<int>(std::floor(std::min(y0, y1))));
        int by = std::min(h, static_cast<int>(std::ceil(std::max(y0, y1))));
        for (int y = ay; y < by; ++y)
            for (int x = ax; x < bx; ++x)
                pixel(x, y, r, g, b);
    }


    void ellipse(double cx, double cy, double rx, double ry,
                 double r, double g, double b) {
        if (rx <= 0 || ry <= 0) return;
        int ax = std::max(0, static_cast<int>(cx - rx - 1));
        int bx = std::min(w, static_cast<int>(cx + rx + 2));
        int ay = std::max(0, static_cast<int>(cy - ry - 1));
        int by = std::min(h, static_cast<int>(cy + ry + 2));
        const double irx = 1.0 / rx, iry = 1.0 / ry;
        for (int y = ay; y < by; ++y) {
            const double dy = (y + 0.5 - cy) * iry;
            for (int x = ax; x < bx; ++x) {
                const double dx = (x + 0.5 - cx) * irx;
                if (dx * dx + dy * dy <= 1.0)
                    pixel(x, y, r, g, b);
            }
        }
    }


    void line(double x0, double y0, double x1, double y1, double thick,
              double r, double g, double b) {
        const double dx = x1 - x0, dy = y1 - y0;
        const int steps = std::max(
            1, static_cast<int>(std::max(std::abs(dx), std::abs(dy))));
        for (int i = 0; i <= steps; ++i) {
            const double a = static_cast<double>(i) / steps;
            ellipse(x0 + dx * a, y0 + dy * a,
                    thick * 0.5, thick * 0.5, r, g, b);
        }
    }


    void background(int shot, double t) {
        for (int y = 0; y < h; ++y) {
            const double yn = static_cast<double>(y) / std::max(1, h - 1);
            for (int x = 0; x < w; ++x) {
                const double xn = static_cast<double>(x) / std::max(1, w - 1);
                const double vignette =
                    std::max(0.0, 1.0 - 0.34 * std::abs(xn - 0.5)
                                      - 0.22 * std::abs(yn - 0.48));
                const double haze = 0.010 + 0.035 * (1.0 - yn)
                                  + 0.012 * std::sin(xn * 9.0 + t * 3.0);
                double r = 0.012 + haze * 0.45;
                double g = 0.034 + haze * 0.95;
                double b = 0.040 + haze * 1.05;


                const double waterline =
                    (shot == 9 || shot == 10) ? 0.80 : 0.66;
                if (yn > waterline) {
                    const double phase = yn * 95.0 + xn * 11.0 + t * 8.0;
                    const double band =
                        0.5 + 0.5 * std::sin(phase + 0.7 * std::sin(xn * 17.0 + t));
                    const double water = 0.055 + band * 0.035;
                    r += water * 0.10;
                    g += water * 0.85;
                    b += water * 0.80;
                }
                const double grain =
                    (static_cast<int>((x * 17 + y * 31 + shot * 13) % 19) - 9)
                    * 0.00045;
                pixel(x, y, (r + grain) * vignette,
                      (g + grain) * vignette, (b + grain) * vignette);
            }
        }
    }


    void beam(double x, double top, double bottom, double spread, double strength,
              double r, double g, double b, double t) {
        int y0 = std::max(0, static_cast<int>(top));
        int y1 = std::min(h, static_cast<int>(bottom));
        for (int y = y0; y < y1; ++y) {
            const double q = static_cast<double>(y - y0) / std::max(1, y1 - y0);
            const double center = x + std::sin(q * 5.0 + t * 2.0) * spread * 0.12;
            const double width = std::max(1.0, spread * (0.12 + 0.88 * q));
            int xa = std::max(0, static_cast<int>(center - width));
            int xb = std::min(w, static_cast<int>(center + width + 1));
            for (int xx = xa; xx < xb; ++xx) {
                const double d = std::abs(xx - center) / width;
                const double a = strength * (1.0 - d) * (1.0 - d)
                               * (0.45 + 0.55 * q);
                const std::size_t k = (static_cast<std::size_t>(y) * w + xx) * 3;
                p[k] = static_cast<unsigned char>(
                    std::min(255.0, p[k] + r * a * 255.0));
                p[k + 1] = static_cast<unsigned char>(
                    std::min(255.0, p[k + 1] + g * a * 255.0));
                p[k + 2] = static_cast<unsigned char>(
                    std::min(255.0, p[k + 2] + b * a * 255.0));
            }
        }
    }


    void architecture(int shot, double t) {
        const double W = w, H = h;
        const double stoneR = 0.035, stoneG = 0.075, stoneB = 0.078;
        if (shot == 7 || shot == 15) {
            for (int i = 0; i < 8; ++i) {
                double x = W * i / 7.0;
                line(x, 0, W * (0.10 + 0.80 * i / 7.0), H * 0.62,
                     3, stoneR, stoneG, stoneB);
            }
            line(0, H * 0.10, W, H * 0.10, 5, 0.035, 0.070, 0.070);
            line(0, H * 0.34, W, H * 0.34, 3, 0.045, 0.085, 0.082);
        } else {
            for (int i = 0; i < 6; ++i) {
                const double x = W * i / 5.0;
                line(x, 0, x + (i - 2.5) * W * 0.07, H * 0.66,
                     3, stoneR, stoneG, stoneB);
            }
            line(0, H * 0.17, W, H * 0.17, 4, stoneR, stoneG, stoneB);
        }
        (void)t;
    }


    void figure(double cx, double waterY, double scale, double turn) {
        const double headR = scale * 0.075;
        const double shoulder = scale * 0.22;
        const double neck = waterY - scale * 0.18;
        ellipse(cx, waterY - scale * 0.48, headR, headR * 1.13,
                0.012, 0.020, 0.023);
        line(cx, waterY - scale * 0.39, cx + turn * scale * 0.06, neck,
             scale * 0.10, 0.014, 0.024, 0.025);
        ellipse(cx + turn * scale * 0.02, waterY - scale * 0.19,
                shoulder, scale * 0.19, 0.014, 0.025, 0.027);
        line(cx - shoulder * 0.78, waterY - scale * 0.20,
             cx - shoulder * 0.93, waterY - scale * 0.02,
             scale * 0.075, 0.012, 0.022, 0.024);
        line(cx + shoulder * 0.78, waterY - scale * 0.20,
             cx + shoulder * 0.93, waterY - scale * 0.02,
             scale * 0.075, 0.012, 0.022, 0.024);
        line(cx - shoulder, waterY - scale * 0.08,
             cx + shoulder, waterY - scale * 0.08,
             1.5, 0.10, 0.15, 0.14);
    }


    void draw(int shot, double t) {
        background(shot, t);
        architecture(shot, t);
        const double W = w, H = h;


        switch (shot) {
        case 7: {
            line(W * 0.08, H * 0.47, W * 0.92, H * 0.47,
                 7, 0.10, 0.13, 0.12);
            line(W * 0.08, H * 0.50, W * 0.92, H * 0.50,
                 3, 0.035, 0.05, 0.05);
            for (int i = 0; i < 10; ++i) {
                double x = W * (0.13 + 0.082 * i);
                double end = H * (0.60 + 0.09 * ((i * 7) % 5) / 4.0);
                line(x, H * 0.12, x + std::sin(t * 4 + i) * 3, end,
                     2.0 + (i % 3), 0.08, 0.12, 0.11);
            }
            for (int i = 0; i < 3; ++i) {
                const double x = W * (0.22 + i * 0.29);
                double pulse = 0.30 + 0.30 * (0.5 + 0.5 * std::sin(t * 24 + i));
                if (i == 1 && std::fmod(t * 14.0, 1.0) > 0.56) pulse *= 0.18;
                beam(x, H * 0.08, H * 0.72, W * 0.13, pulse,
                     0.75, 0.48, 0.20, t);
                ellipse(x, H * 0.09, 8, 5,
                        0.72 * pulse, 0.36 * pulse, 0.12 * pulse);
            }
            break;
        }
        case 8: {
            beam(W * 0.51, H * 0.03, H * 0.73, W * 0.24, 0.62,
                 0.45, 0.68, 0.60, t);
            ellipse(W * 0.51, H * 0.09, 12, 8, 0.55, 0.61, 0.51);
            figure(W * 0.51, H * 0.66, H * 0.58, 0);
            break;
        }
        case 9: {
            ellipse(W * 0.50, H * 0.37, W * 0.31, H * 0.21,
                    0.07, 0.10, 0.10);
            ellipse(W * 0.50, H * 0.37, W * 0.27, H * 0.17,
                    0.018, 0.027, 0.029);
            for (int row = 0; row < 5; ++row)
                for (int col = 0; col < 9; ++col) {
                    const double x = W * (0.31 + col * 0.047);
                    const double y = H * (0.27 + row * 0.045);
                    ellipse(x, y, 2.2, 2.2, 0.10, 0.14, 0.14);
                }
            beam(W * 0.88, H * 0.05, H * 0.77, W * 0.16, 0.58,
                 0.66, 0.73, 0.65, t);
            for (int i = 0; i < 11; ++i) {
                double x = W * (0.30 + i * 0.04);
                double y = H * 0.54 + std::sin(i * 3.2) * H * 0.015;
                ellipse(x, y, 3, 4, 0.40, 0.57, 0.55);
            }
            const double dripY = H * (0.56 + 0.23 * t);
            line(W * 0.52, H * 0.55, W * 0.52, dripY,
                 1.5, 0.32, 0.54, 0.53);
            ellipse(W * 0.52, dripY, 3, 5, 0.42, 0.68, 0.66);
            break;
        }
        case 10: {
            const double push = t * W * 0.018;
            beam(W * 0.73 - push, H * 0.04, H * 0.86, W * 0.24,
                 0.22, 0.22, 0.53, 0.52, t);


            rect(0, H * 0.70, W, H, 0.010, 0.025, 0.026);
            line(W * 0.33 - push, H * 0.19,
                 W * 0.42 - push, H * 0.48,
                 W * 0.27, 0.008, 0.016, 0.018);
            line(W * 0.42 - push, H * 0.48,
                 W * 0.71 - push, H * 0.62,
                 W * 0.24, 0.008, 0.016, 0.018);
            line(W * 0.49 - push, H * 0.51,
                 W * 0.48 - push, H * 0.78,
                 W * 0.20, 0.008, 0.016, 0.018);


            line(W * 0.33 - push, H * 0.19,
                 W * 0.42 - push, H * 0.48,
                 3.5, 0.40, 0.75, 0.68);
            line(W * 0.42 - push, H * 0.48,
                 W * 0.71 - push, H * 0.62,
                 4.0, 0.48, 0.82, 0.73);


            for (int i = 0; i < 5; ++i) {
                const double x = W * (0.47 + i * 0.045) - push;
                const double startY = H * (0.52 + i * 0.018);
                const double endY = std::min(H * 0.84, startY + H * 0.13);
                line(x, startY, x + 2.0, endY,
                     1.4, 0.20, 0.48, 0.46);
            }
            const double dropX = W * 0.62 - push;
            const double dropY = H * (0.64 + 0.26 * t);
            line(dropX, H * 0.63, dropX, dropY,
                 1.3, 0.31, 0.60, 0.57);
            ellipse(dropX, dropY, 2.5, 4.5, 0.45, 0.78, 0.72);
            break;
        }
        case 11: {
            // Hold nearly still until about 40% of the shot. Then the shoulders
            // rise sharply over roughly 15 frames and remain locked in place.
            constexpr double onset = 38.0 / 96.0;
            constexpr double movementDuration = 15.0 / 96.0;
            const double u = std::clamp((t - onset) / movementDuration, 0.0, 1.0);
            const double shoulderSnap = u * u * (3.0 - 2.0 * u);
            const double slowChestRise = 0.002 * std::min(t / onset, 1.0);
            const double rise = slowChestRise + 0.018 * shoulderSnap;


            beam(W * 0.52, H * 0.02, H * 0.82, W * 0.27,
                 0.29, 0.05, 0.42, 0.44, t);
            beam(W * 0.30, H * 0.18, H * 0.79, W * 0.24,
                 0.38, 0.52, 0.035, 0.045, t);


            const double cx = W * 0.51;
            const double shoulderY = H * (0.69 - rise);
            const double neckTop = H * (0.36 - slowChestRise * 0.45);
            const double neckBottom = H * (0.63 - slowChestRise);


            rect(cx - W * 0.055, neckTop, cx + W * 0.055, neckBottom,
                 0.010, 0.018, 0.020);
            ellipse(cx, neckTop + H * 0.015, W * 0.13, H * 0.045,
                    0.010, 0.018, 0.020);
            line(cx - W * 0.055, neckBottom, cx - W * 0.25, shoulderY,
                 W * 0.13, 0.010, 0.018, 0.020);
            line(cx + W * 0.055, neckBottom, cx + W * 0.25, shoulderY,
                 W * 0.13, 0.010, 0.018, 0.020);
            line(cx - W * 0.25, shoulderY, cx + W * 0.25, shoulderY,
                 H * 0.12, 0.010, 0.018, 0.020);


            ellipse(cx, neckTop + H * 0.035, W * 0.115, H * 0.13,
                    0.008, 0.013, 0.015);
            for (int i = 0; i < 7; ++i) {
                const double hx = cx - W * 0.085 + i * W * 0.028;
                const double hy = neckTop + H * (0.10 + 0.025 * (i % 3));
                line(hx, hy, hx + std::sin(i * 2.3) * W * 0.008,
                     neckBottom + H * 0.055,
                     2.0, 0.018, 0.025, 0.026);
            }
            line(cx - W * 0.11, neckTop + H * 0.01,
                 cx - W * 0.22, shoulderY + H * 0.015,
                 3.0, 0.48, 0.055, 0.065);
            line(cx - W * 0.22, shoulderY + H * 0.015,
                 cx - W * 0.31, shoulderY + H * 0.04,
                 3.0, 0.40, 0.045, 0.055);


            // Water motion continues independently while her posture holds.
            for (int i = 0; i < 5; ++i) {
                const double spread = W * (0.09 + i * 0.055);
                const double y = H * (0.70 + i * 0.018)
                               + std::sin(t * 12.0 + i * 1.7) * H * 0.003;
                line(cx - spread, y, cx + spread, y,
                     1.5, 0.07 + 0.02 * (1.0 - t),
                     0.17 + 0.03 * (1.0 - t), 0.16);
            }
            break;
        }
        case 12: {
            beam(W * (0.62 - 0.12 * t), H * 0.02, H * 0.70,
                 W * 0.29, 0.48, 0.53, 0.67, 0.61, t);
            const double cx = W * (0.42 + 0.08 * t);
            figure(cx, H * 0.68, H * 0.62, t - 0.5);
            for (int i = 0; i < 4; ++i)
                ellipse(W * (0.37 + i * 0.09) + std::sin(t * 6 + i) * 4,
                        H * 0.68 + std::sin(t * 8 + i * 2) * 4,
                        W * 0.055, 4, 0.08, 0.19, 0.17);
            break;
        }
        case 13: {
            const double cx = W * (0.42 + 0.14 * t);
            beam(cx + W * 0.08, H * 0.20, H * 0.79, W * 0.25, 0.68,
                 0.77, 0.63, 0.29, t);
            rect(cx - W * 0.13, H * 0.58, cx + W * 0.14, H * 0.71,
                 0.035, 0.060, 0.055);
            rect(cx - W * 0.11, H * 0.56, cx + W * 0.12, H * 0.59,
                 0.12, 0.16, 0.13);
            line(cx - W * 0.11, H * 0.60, cx + W * 0.12, H * 0.60,
                 3, 0.16, 0.20, 0.16);
            ellipse(cx + W * 0.07, H * 0.57, 5, 4, 0.94, 0.73, 0.30);
            for (int i = 0; i < 4; ++i)
                ellipse(cx - W * 0.12 + i * W * 0.08,
                        H * 0.73 + std::sin(t * 8 + i) * 3,
                        W * 0.04, 3, 0.08, 0.18, 0.16);
            break;
        }
        case 14: {
            rect(W * 0.35, H * 0.20, W * 0.65, H * 0.63,
                 0.045, 0.075, 0.070);
            rect(W * 0.39, H * 0.24, W * 0.61, H * 0.59,
                 0.018, 0.032, 0.031);
            const double glow = 0.24 + 0.22 * t;
            ellipse(W * 0.51, H * 0.43, W * 0.17, H * 0.21,
                    0.04, glow, 0.07);
            ellipse(W * 0.51, H * 0.46, W * 0.075, H * 0.12,
                    0.10, 0.68, 0.19);
            for (int i = 0; i < 4; ++i)
                line(W * (0.455 + i * 0.035), H * 0.43,
                     W * (0.445 + i * 0.045), H * 0.31,
                     7, 0.12, 0.70, 0.20);
            line(W * 0.45, H * 0.48, W * 0.38, H * 0.43,
                 8, 0.10, 0.61, 0.17);
            line(W * 0.45, H * 0.56, W * 0.57, H * 0.56,
                 8, 0.10, 0.61, 0.17);
            beam(W * 0.50, H * 0.25, H * 0.75, W * 0.25, 0.32,
                 0.08, 0.55, 0.14, t);
            break;
        }
        case 15: {
            rect(0, 0, W * 0.13, H, 0.018, 0.027, 0.028);
            rect(W * 0.87, 0, W, H, 0.018, 0.027, 0.028);
            line(W * 0.13, 0, W * 0.13, H * 0.70,
                 8, 0.075, 0.10, 0.095);
            line(W * 0.87, 0, W * 0.87, H * 0.70,
                 8, 0.075, 0.10, 0.095);
            beam(W * (0.58 - 0.08 * t), H * 0.05, H * 0.78,
                 W * 0.14, 0.38, 0.30, 0.48, 0.43, t);
            figure(W * (0.58 - 0.16 * t), H * 0.67, H * 0.57, 0.2);
            line(W * 0.16, H * 0.55, W * 0.84, H * 0.55,
                 4, 0.035, 0.052, 0.05);
            break;
        }
        }
    }
};
}


int main(int argc, char** argv) {
    if (argc != 7) {
        std::fprintf(stderr, "usage: render SHOT WIDTH HEIGHT TOTAL FIRST COUNT\n");
        return 2;
    }


    int shot = 0;
    const std::string_view name(argv[1]);
    if      (name == "S07") shot = 7;
    else if (name == "S08") shot = 8;
    else if (name == "S09") shot = 9;
    else if (name == "S10") shot = 10;
    else if (name == "S11") shot = 11;
    else if (name == "S12") shot = 12;
    else if (name == "S13") shot = 13;
    else if (name == "S14") shot = 14;
    else if (name == "S15") shot = 15;
    else {
        std::fprintf(stderr, "unknown shot name\n");
        return 2;
    }


    char* end = nullptr;
    auto parse = [&](int index, int& out) {
        end = nullptr;
        long v = std::strtol(argv[index], &end, 10);
        if (argv[index][0] == '\0' || end == argv[index] || *end != '\0' ||
            v < 0 || v > 1000000)
            return false;
        out = static_cast<int>(v);
        return true;
    };


    int width, height, total, first, count;
    if (!parse(2, width) || !parse(3, height) || !parse(4, total) ||
        !parse(5, first) || !parse(6, count) ||
        width <= 0 || height <= 0 || total <= 0 ||
        first > total || count > total - first ||
        static_cast<std::uint64_t>(width) * height > 100000000ULL) {
        std::fprintf(stderr, "bad arguments\n");
        return 2;
    }


    Image image(width, height);
    for (int frame = first; frame < first + count; ++frame) {
        const double t = total <= 1 ? 0.0 :
            std::clamp(static_cast<double>(frame) / (total - 1), 0.0, 1.0);
        image.draw(shot, t);
        const std::size_t bytes = image.p.size();
        if (std::fwrite(image.p.data(), 1, bytes, stdout) != bytes) {
            std::fprintf(stderr, "stdout write failed\n");
            return 1;
        }
    }
    return 0;
}