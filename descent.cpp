#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#include <vector>


namespace {
constexpr double PI = 3.14159265358979323846;


struct Renderer {
    int w, h;
    std::vector<unsigned char> rgb;


    Renderer(int width, int height)
        : w(width), h(height),
          rgb(static_cast<std::size_t>(width) * height * 3) {}


    void pixel(int x, int y, double r, double g, double b) {
        if (x < 0 || y < 0 || x >= w || y >= h) return;
        const std::size_t k = (static_cast<std::size_t>(y) * w + x) * 3;
        rgb[k] = static_cast<unsigned char>(std::clamp(r, 0.0, 1.0) * 255.0);
        rgb[k + 1] = static_cast<unsigned char>(std::clamp(g, 0.0, 1.0) * 255.0);
        rgb[k + 2] = static_cast<unsigned char>(std::clamp(b, 0.0, 1.0) * 255.0);
    }


    void addPixel(int x, int y, double r, double g, double b, double a) {
        if (x < 0 || y < 0 || x >= w || y >= h) return;
        const std::size_t k = (static_cast<std::size_t>(y) * w + x) * 3;
        rgb[k] = static_cast<unsigned char>(std::min(255.0, rgb[k] + r * a * 255.0));
        rgb[k + 1] = static_cast<unsigned char>(std::min(255.0, rgb[k + 1] + g * a * 255.0));
        rgb[k + 2] = static_cast<unsigned char>(std::min(255.0, rgb[k + 2] + b * a * 255.0));
    }


    void rect(double x0, double y0, double x1, double y1,
              double r, double g, double b) {
        const int ax = std::max(0, static_cast<int>(std::floor(std::min(x0, x1))));
        const int bx = std::min(w, static_cast<int>(std::ceil(std::max(x0, x1))));
        const int ay = std::max(0, static_cast<int>(std::floor(std::min(y0, y1))));
        const int by = std::min(h, static_cast<int>(std::ceil(std::max(y0, y1))));
        for (int y = ay; y < by; ++y)
            for (int x = ax; x < bx; ++x)
                pixel(x, y, r, g, b);
    }


    void ellipse(double cx, double cy, double rx, double ry,
                 double r, double g, double b) {
        if (rx <= 0.0 || ry <= 0.0) return;
        const int ax = std::max(0, static_cast<int>(cx - rx - 1));
        const int bx = std::min(w, static_cast<int>(cx + rx + 2));
        const int ay = std::max(0, static_cast<int>(cy - ry - 1));
        const int by = std::min(h, static_cast<int>(cy + ry + 2));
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


    void line(double x0, double y0, double x1, double y1, double thickness,
              double r, double g, double b) {
        const double dx = x1 - x0, dy = y1 - y0;
        const int steps = std::max(
            1, static_cast<int>(std::max(std::abs(dx), std::abs(dy))));
        const double radius = std::max(0.5, thickness * 0.5);
        for (int i = 0; i <= steps; ++i) {
            const double a = static_cast<double>(i) / steps;
            ellipse(x0 + dx * a, y0 + dy * a, radius, radius, r, g, b);
        }
    }


    void capsule(double x0, double y0, double x1, double y1, double width,
                 double r, double g, double b) {
        line(x0, y0, x1, y1, width, r, g, b);
    }


    void beam(double x, double top, double bottom, double spread,
              double strength, double r, double g, double b, double phase) {
        const int y0 = std::max(0, static_cast<int>(top));
        const int y1 = std::min(h, static_cast<int>(bottom));
        for (int y = y0; y < y1; ++y) {
            const double q = static_cast<double>(y - y0) /
                             std::max(1, y1 - y0);
            const double center = x + std::sin(q * 4.0 + phase) * spread * 0.08;
            const double half = std::max(1.0, spread * (0.10 + 0.90 * q));
            const int xa = std::max(0, static_cast<int>(center - half));
            const int xb = std::min(w, static_cast<int>(center + half + 1));
            for (int xx = xa; xx < xb; ++xx) {
                const double d = std::abs(xx - center) / half;
                const double a = strength * (1.0 - d) * (1.0 - d)
                               * (0.38 + 0.62 * q);
                addPixel(xx, y, r, g, b, a);
            }
        }
    }


    void base(int shot, double t) {
        for (int y = 0; y < h; ++y) {
            const double yn = static_cast<double>(y) / std::max(1, h - 1);
            for (int x = 0; x < w; ++x) {
                const double xn = static_cast<double>(x) / std::max(1, w - 1);
                const double vignette = std::max(
                    0.0, 1.0 - 0.24 * std::abs(xn - 0.5)
                              - 0.15 * std::abs(yn - 0.5));
                const double haze = 0.014 + 0.025 * (1.0 - yn)
                                  + 0.008 * (0.5 + 0.5 *
                                    std::sin(xn * 8.0 + t * 2.0));
                double r = 0.017 + haze * 0.50;
                double g = 0.042 + haze * 0.98;
                double b = 0.045 + haze * 0.88;
                if (yn > 0.63) {
                    const double ripple =
                        0.5 + 0.5 * std::sin(yn * 95.0 + xn * 23.0 + t * 9.0);
                    const double water = 0.025 + 0.035 * ripple;
                    r += water * 0.18;
                    g += water * 0.83;
                    b += water * 0.74;
                }
                pixel(x, y, r * vignette, g * vignette, b * vignette);
            }
        }


        for (int i = 0; i < 7; ++i) {
            const double y = h * (0.18 + 0.085 * i)
                           + std::sin(t * 2.0 + i) * h * 0.012;
            line(0, y, w, y + std::sin(t + i) * h * 0.015,
                 std::max(2.0, h * 0.012), 0.035, 0.075, 0.070);
        }
        (void)shot;
    }


    void waterRipples(double cx, double cy, double t, int count = 5) {
        for (int i = 0; i < count; ++i) {
            const double phase = std::fmod(t * 0.20 + i * 0.19, 1.0);
            const double rx = w * (0.025 + phase * 0.28);
            const double ry = h * (0.008 + phase * 0.055);
            double px = cx + rx, py = cy;
            for (int s = 1; s <= 72; ++s) {
                const double a = 2.0 * PI * s / 72.0;
                const double nx = cx + rx * std::cos(a);
                const double ny = cy + ry * std::sin(a);
                line(px, py, nx, ny, 1.5, 0.12, 0.25, 0.22);
                px = nx;
                py = ny;
            }
        }
    }


    void draw(int shot, double t) {
        base(shot, t);
        const double W = w, H = h;
        const double flicker =
            0.72 + 0.28 * (0.5 + 0.5 * std::sin(t * 43.0 + shot));


        switch (shot) {
        case 16: {
            rect(W * 0.13, H * 0.08, W * 0.87, H * 0.73,
                 0.028, 0.052, 0.050);
            for (int i = 0; i < 7; ++i) {
                const double y = H * (0.18 + i * 0.075);
                const double x = W * (0.25 + i * 0.045);
                line(x, y, W * (0.77 - i * 0.045), y,
                     H * 0.018, 0.10, 0.14, 0.12);
                line(x, y + H * 0.018, W * (0.77 - i * 0.045),
                     y + H * 0.018, 2.0, 0.18, 0.23, 0.19);
                for (int j = 0; j < 9; ++j) {
                    const double sx = W * (0.28 + j * 0.055)
                                    + std::sin(t * 7.0 + j) * 2.0;
                    const double sy = y + H * 0.018;
                    line(sx, sy, sx + std::sin(j * 2.0 + t) * W * 0.012,
                         sy + H * 0.067, 1.6, 0.22, 0.40, 0.35);
                }
            }
            rect(0, H * 0.76, W, H, 0.018, 0.045, 0.043);
            waterRipples(W * 0.54, H * 0.83, t, 4);
            beam(W * 0.50, H * 0.03, H * 0.72, W * 0.30,
                 0.25 * flicker, 0.72, 0.46, 0.20, 0.0);
            break;
        }
        case 17: {
            // Close, low submerged tread: silt curls up and the surface
            // breaks over the step edge. No figure or footwear is depicted.
            rect(0, H * 0.20, W, H * 0.73, 0.027, 0.055, 0.052);
            line(0, H * 0.61, W, H * 0.61, H * 0.10,
                 0.075, 0.105, 0.095);
            line(0, H * 0.66, W, H * 0.66, 3.0,
                 0.15, 0.20, 0.17);
            rect(0, H * 0.72, W, H, 0.018, 0.050, 0.047);


            // Step edge and submerged tread plane.
            line(W * 0.08, H * 0.69, W * 0.92, H * 0.69,
                 H * 0.025, 0.11, 0.15, 0.13);
            line(W * 0.08, H * 0.71, W * 0.92, H * 0.71,
                 2.0, 0.22, 0.29, 0.23);
            for (int i = 0; i < 8; ++i) {
                const double x = W * (0.08 + i * 0.12);
                line(x, H * 0.74, x + W * 0.10, H * 0.79,
                     1.5, 0.07, 0.14, 0.13);
            }


            // Rising curls of silt drift away from the tread.
            for (int i = 0; i < 12; ++i) {
                const double x = W * (0.16 + i * 0.057)
                               + std::sin(t * 3.0 + i * 1.7) * W * 0.018;
                const double drift = std::sin(t * 4.0 + i * 1.3);
                const double y0 = H * (0.70 + 0.025 * (i % 3));
                const double y1 = y0 - H * (0.08 + 0.055 *
                                          (0.5 + 0.5 * std::sin(t * 2.0 + i)));
                line(x, y0, x + drift * W * 0.035, y1,
                     1.5, 0.12, 0.19, 0.16);
                ellipse(x + drift * W * 0.035, y1, 2.0, 2.0,
                        0.16, 0.22, 0.18);
            }


            // Surface sheet crests over the tread edge.
            for (int i = 0; i < 9; ++i) {
                const double x = W * (0.06 + i * 0.11);
                const double y = H * 0.62 + std::sin(t * 5.0 + i) * H * 0.012;
                line(x, y, x + W * 0.075, y + H * 0.035,
                     2.0, 0.20, 0.32, 0.28);
                line(x + W * 0.075, y + H * 0.035,
                     x + W * 0.12, H * 0.68,
                     1.5, 0.13, 0.23, 0.20);
            }
            beam(W * 0.76, H * 0.02, H * 0.65, W * 0.21,
                 0.22 * flicker, 0.68, 0.43, 0.17, 0.0);
            break;
        }
        case 18: {
            rect(W * 0.28, 0, W * 0.72, H, 0.024, 0.044, 0.043);
            line(W * 0.39, H * 0.04, W * 0.39, H * 0.91,
                 6, 0.10, 0.15, 0.14);
            line(W * 0.61, H * 0.04, W * 0.61, H * 0.91,
                 6, 0.10, 0.15, 0.14);
            for (int i = 0; i < 12; ++i) {
                const double y = H * (0.08 + i * 0.072);
                line(W * 0.39, y, W * 0.61, y, 4, 0.12, 0.17, 0.15);
                for (int j = 0; j < 4; ++j) {
                    const double x = W * (0.40 + j * 0.065);
                    line(x, y, x + W * 0.015, y + H * 0.055,
                         1.3, 0.22, 0.38, 0.34);
                }
            }
            const double rise = t * H * 0.20;
            ellipse(W * 0.50, H * 0.49 - rise, W * 0.025, H * 0.035,
                    0.008, 0.015, 0.015);
            line(W * 0.50, H * 0.52 - rise, W * 0.50, H * 0.68 - rise,
                 H * 0.035, 0.008, 0.015, 0.015);
            line(W * 0.50, H * 0.55 - rise, W * 0.43, H * 0.63 - rise,
                 H * 0.018, 0.008, 0.015, 0.015);
            line(W * 0.50, H * 0.55 - rise, W * 0.59, H * 0.60 - rise,
                 H * 0.018, 0.008, 0.015, 0.015);
            line(W * 0.50, H * 0.68 - rise, W * 0.44, H * 0.78 - rise,
                 H * 0.018, 0.008, 0.015, 0.015);
            line(W * 0.50, H * 0.68 - rise, W * 0.57, H * 0.77 - rise,
                 H * 0.018, 0.008, 0.015, 0.015);
            beam(W * 0.52, H * 0.02, H * 0.95, W * 0.22,
                 0.28, 0.65, 0.43, 0.19, t * 0.2);
            break;
        }
        case 19: {
            rect(W * 0.18, 0, W * 0.82, H, 0.023, 0.043, 0.042);
            for (int i = 0; i < 10; ++i)
                line(W * 0.26, H * (0.08 + i * 0.09),
                     W * 0.74, H * (0.08 + i * 0.09),
                     3, 0.11, 0.16, 0.14);
            const double climb = t * H * 0.21;
            const double cx = W * 0.49;
            ellipse(cx, H * 0.52 - climb, W * 0.025, H * 0.034,
                    0.008, 0.014, 0.014);
            line(cx, H * 0.55 - climb, cx, H * 0.70 - climb,
                 H * 0.045, 0.008, 0.014, 0.014);
            line(cx, H * 0.58 - climb, W * 0.38, H * 0.47 - climb,
                 H * 0.020, 0.008, 0.014, 0.014);
            line(cx, H * 0.58 - climb, W * 0.62, H * 0.44 - climb,
                 H * 0.020, 0.008, 0.014, 0.014);
            line(cx, H * 0.70 - climb, W * 0.42, H * 0.81 - climb,
                 H * 0.022, 0.008, 0.014, 0.014);
            line(cx, H * 0.70 - climb, W * 0.60, H * 0.78 - climb,
                 H * 0.022, 0.008, 0.014, 0.014);
            const double swing = std::sin(t * 2.0 * PI) * W * 0.17;
            beam(W * 0.50 + swing, H * 0.30, H * 0.86, W * 0.38,
                 0.39, 0.73, 0.50, 0.23, t * 5.0);
            break;
        }
        case 20: {
            // The corridor dolly continues; a travelling pressure wave
            // ripples the water and briefly disrupts one neon strip.
            line(W * 0.05, H * 0.18, W * 0.43, H * 0.45,
                 5, 0.12, 0.17, 0.16);
            line(W * 0.95, H * 0.18, W * 0.57, H * 0.45,
                 5, 0.12, 0.17, 0.16);
            line(W * 0.05, H * 0.18, W * 0.05, H * 0.76,
                 5, 0.10, 0.14, 0.13);
            line(W * 0.95, H * 0.18, W * 0.95, H * 0.76,
                 5, 0.10, 0.14, 0.13);
            rect(0, H * 0.66, W, H, 0.018, 0.047, 0.044);


            const double dolly = t * W * 0.025;
            for (int i = 0; i < 8; ++i) {
                const double q = i / 7.0;
                const double y = H * (0.25 + q * 0.55);
                const double left = W * (0.20 - q * 0.19) - dolly * q;
                const double right = W * (0.80 + q * 0.19) + dolly * q;
                const double wave = std::abs(t - 0.52);
                const bool stutter = wave < 0.12 && i == 4;
                const double neon = stutter
                    ? (std::fmod(t * 26.0, 1.0) < 0.48 ? 0.045 : 0.0)
                    : 0.16;
                line(left, y, left + W * 0.12, y + H * 0.01,
                     2.0, neon, 0.35, 0.30);
                line(right - W * 0.12, y, right, y + H * 0.01,
                     2.0, 0.16, 0.35, 0.30);
            }
            for (int i = 0; i < 5; ++i) {
                const double x = W * (0.18 + 0.16 * i);
                line(x, H * 0.64, x + std::sin(t * 5.0 + i) * W * 0.025,
                     H * (0.88 + 0.02 * (i % 2)),
                     2.0, 0.09, 0.23, 0.20);
            }


            const double waveX = W * (-0.15 + 1.30 * t);
            for (int i = 0; i < 4; ++i) {
                const double y = H * (0.74 + i * 0.047);
                const double radius = W * (0.12 + i * 0.035);
                line(waveX - radius, y, waveX + radius, y + H * 0.012,
                     2.2, 0.18, 0.35, 0.30);
            }
            beam(W * 0.52 - dolly * 0.2, H * 0.04, H * 0.74, W * 0.28,
                 0.18 * flicker, 0.68, 0.43, 0.18, 0.0);
            break;
        }
        case 21: {
            rect(0, H * 0.58, W, H, 0.022, 0.057, 0.053);
            const double bx = W * (0.48 + 0.20 * t);
            const double by = H * (0.54 + 0.035 * std::sin(t * 2.0 * PI));
            line(bx - W * 0.13, by, bx, by - H * 0.11,
                 2, 0.48, 0.48, 0.37);
            line(bx, by - H * 0.11, bx + W * 0.13, by,
                 2, 0.48, 0.48, 0.37);
            line(bx - W * 0.13, by, bx + W * 0.13, by,
                 2, 0.61, 0.57, 0.40);
            line(bx - W * 0.10, by - H * 0.012,
                 bx + W * 0.10, by - H * 0.012,
                 2, 0.62, 0.58, 0.42);
            const double bloom = 0.18 + 0.12 * t;
            ellipse(bx - W * 0.03, by + H * 0.12,
                    W * bloom, H * bloom * 0.28, 0.018, 0.033, 0.030);
            ellipse(bx - W * 0.07, by + H * 0.14,
                    W * bloom * 0.56, H * bloom * 0.20,
                    0.012, 0.022, 0.021);
            for (int i = 0; i < 9; ++i) {
                const double x = bx - W * 0.20 + i * W * 0.045;
                line(x, by + H * 0.07, x + std::sin(i * 4.0 + t) * 4,
                     by + H * (0.13 + 0.025 * (i % 3)),
                     1.5, 0.015, 0.025, 0.024);
            }
            waterRipples(bx, by + H * 0.07, t, 3);
            break;
        }
        case 22: {
            // The boat rises by itself. No hand or body part is shown.
            rect(0, H * 0.62, W, H, 0.018, 0.050, 0.047);
            const double lift = std::clamp(t * 1.55, 0.0, 1.0);
            const double boatX = W * 0.50;
            const double boatY = H * (0.76 - 0.70 * lift);
            const double boatHalf = W * 0.12;


            // Folded-paper boat silhouette, climbing upward and out of frame.
            line(boatX - boatHalf, boatY, boatX, boatY - H * 0.075,
                 2, 0.56, 0.51, 0.37);
            line(boatX, boatY - H * 0.075, boatX + boatHalf, boatY,
                 2, 0.56, 0.51, 0.37);
            line(boatX - boatHalf, boatY, boatX + boatHalf, boatY,
                 2, 0.62, 0.57, 0.41);
            line(boatX - W * 0.085, boatY - H * 0.012,
                 boatX + W * 0.085, boatY - H * 0.012,
                 2, 0.62, 0.57, 0.42);


            // Water sheets from the underside as it rises.
            if (lift > 0.10 && lift < 0.92) {
                for (int i = 0; i < 7; ++i) {
                    const double x = boatX - W * 0.085 + i * W * 0.028;
                    const double length = H * (0.025 + 0.06 *
                        (0.5 + 0.5 * std::sin(i * 3.1 + t * 7.0)));
                    line(x, boatY + H * 0.012, x + std::sin(i + t * 5.0) * 2,
                         boatY + H * 0.012 + length,
                         1.4, 0.19, 0.32, 0.28);
                }
            }


            // A chain of falling drops returns to the point of lift.
            for (int i = 0; i < 8; ++i) {
                const double phase = std::fmod(t * 1.6 + i * 0.13, 1.0);
                const double x = boatX + std::sin(i * 2.3) * W * 0.075;
                const double y = boatY + H * 0.025 + phase * H * 0.42;
                if (y < H * 0.91) {
                    ellipse(x, y, 1.8, 3.0, 0.28, 0.43, 0.38);
                    line(x, y - H * 0.025, x, y - H * 0.005,
                         1.0, 0.17, 0.29, 0.26);
                }
            }
            waterRipples(W * 0.50, H * 0.82, t, 4);
            break;
        }
        case 23: {
            rect(W * 0.20, H * 0.14, W * 0.80, H * 0.68,
                 0.055, 0.075, 0.068);
            rect(W * 0.25, H * 0.19, W * 0.75, H * 0.63,
                 0.016, 0.028, 0.027);
            for (int i = 0; i < 9; ++i) {
                const double x = W * (0.31 + 0.045 * i);
                line(x, H * 0.25, x, H * 0.56, 2, 0.14, 0.17, 0.15);
            }
            for (int i = 0; i < 8; ++i) {
                const double y = H * (0.29 + 0.035 * i);
                line(W * 0.30, y, W * 0.70, y, 1.5, 0.12, 0.16, 0.14);
            }
            for (int i = 0; i < 13; ++i) {
                const double x = W * (0.27 + 0.039 * i);
                const double end = H * (0.78 + 0.07 * (i % 4) / 3.0);
                line(x, H * 0.59, x + std::sin(i * 2.1 + t * 4.0) * 3,
                     end, 1.6, 0.22, 0.39, 0.34);
            }
            beam(W * 0.50, H * 0.02, H * 0.72, W * 0.20,
                 0.13 * flicker, 0.72, 0.45, 0.18, 0.0);
            break;
        }
        case 24: {
            rect(0, H * 0.64, W, H, 0.017, 0.046, 0.043);
            const double bob = std::sin(t * 2.0 * PI * 5.0) * H * 0.018;
            const double cx = W * 0.50;
            ellipse(cx, H * 0.35 + bob, W * 0.035, H * 0.052,
                    0.008, 0.014, 0.014);
            line(cx, H * 0.40 + bob, cx, H * 0.66 + bob,
                 W * 0.10, 0.008, 0.014, 0.014);
            line(cx - W * 0.035, H * 0.46 + bob,
                 cx - W * 0.16, H * 0.58 + bob,
                 W * 0.035, 0.008, 0.014, 0.014);
            line(cx + W * 0.035, H * 0.46 + bob,
                 cx + W * 0.15, H * 0.55 + bob,
                 W * 0.035, 0.008, 0.014, 0.014);
            line(cx - W * 0.025, H * 0.64 + bob,
                 cx - W * 0.13, H * 0.83 + bob,
                 W * 0.045, 0.008, 0.014, 0.014);
            line(cx + W * 0.025, H * 0.64 + bob,
                 cx + W * 0.15, H * 0.79 + bob,
                 W * 0.045, 0.008, 0.014, 0.014);
            for (int i = 0; i < 20; ++i) {
                const double x = W * (0.29 + 0.022 * i)
                               + std::sin(t * 11.0 + i) * W * 0.018;
                const double y = H * (0.70 + 0.18 * ((i * 7) % 9) / 8.0);
                ellipse(x, y, 2.0, 3.0, 0.12, 0.27, 0.24);
            }
            beam(cx, H * 0.18, H * 0.80, W * 0.36, 0.42,
                 0.77, 0.51, 0.22, t * 7.0);
            break;
        }
        case 25: {
            rect(0, H * 0.18, W, H * 0.65, 0.034, 0.062, 0.058);
            rect(0, H * 0.18, W * 0.12, H * 0.72, 0.025, 0.045, 0.043);
            rect(W * 0.88, H * 0.18, W, H * 0.72, 0.025, 0.045, 0.043);
            rect(W * 0.12, H * 0.48, W * 0.88, H * 0.68,
                 0.070, 0.091, 0.078);
            line(W * 0.12, H * 0.68, W * 0.88, H * 0.68,
                 4, 0.13, 0.15, 0.12);
            rect(0, H * 0.73, W, H, 0.017, 0.048, 0.045);
            for (int i = 0; i < 13; ++i) {
                const double y = H * (0.76 + 0.012 * (i % 5));
                const double x0 = W * (0.05 + 0.072 * i);
                line(x0, y, x0 + W * 0.16, y - H * 0.025,
                     2, 0.20, 0.34, 0.29);
                line(x0 + W * 0.16, y - H * 0.025,
                     x0 + W * 0.22, y - H * 0.025,
                     1.4, 0.22, 0.36, 0.31);
            }
            beam(W * 0.52, H * 0.04, H * 0.61, W * 0.28,
                 0.20 * flicker, 0.70, 0.43, 0.18, 0.0);
            break;
        }
        case 26: {
            rect(0, 0, W, H, 0.012, 0.040, 0.041);
            const double cx = W * (0.47 + 0.12 * t);
            ellipse(cx, H * 0.43, W * 0.035, H * 0.055,
                    0.006, 0.018, 0.020);
            line(cx, H * 0.48, cx - W * 0.02, H * 0.68,
                 W * 0.09, 0.006, 0.018, 0.020);
            line(cx, H * 0.52, cx - W * 0.15, H * 0.60,
                 W * 0.035, 0.006, 0.018, 0.020);
            line(cx, H * 0.52, cx + W * 0.14, H * 0.63,
                 W * 0.035, 0.006, 0.018, 0.020);
            line(cx - W * 0.02, H * 0.68, cx - W * 0.14, H * 0.82,
                 W * 0.04, 0.006, 0.018, 0.020);
            line(cx - W * 0.02, H * 0.68, cx + W * 0.10, H * 0.80,
                 W * 0.04, 0.006, 0.018, 0.020);
            for (int i = 0; i < 24; ++i) {
                const double x = W * (0.14 + 0.031 * i)
                               + std::sin(i * 3.0 + t * 5.0) * W * 0.015;
                const double y = H * (0.79 - 0.55 *
                                      std::fmod(t * 0.7 + i * 0.091, 1.0));
                ellipse(x, y, 2.0 + (i % 3), 2.0 + (i % 3),
                        0.11, 0.25, 0.23);
            }
            for (int i = 0; i < 40; ++i) {
                const double x = W * std::fmod(i * 0.618, 1.0);
                const double y = H * std::fmod(i * 0.371 + t * 0.12, 1.0);
                ellipse(x, y, 1.2, 1.2, 0.12, 0.20, 0.18);
            }
            beam(W * 0.52, H * 0.02, H * 0.84, W * 0.30,
                 0.16, 0.18, 0.39, 0.34, t);
            break;
        }
        case 27: {
            rect(0, H * 0.58, W, H, 0.015, 0.043, 0.042);
            const double rise = H * (0.14 + 0.10 * t);
            const double cx = W * 0.50;
            ellipse(cx, H * 0.68 - rise, W * 0.075, H * 0.105,
                    0.010, 0.020, 0.020);
            ellipse(cx, H * 0.72 - rise, W * 0.11, H * 0.08,
                    0.012, 0.024, 0.023);
            line(cx - W * 0.15, H * 0.70 - rise,
                 cx + W * 0.15, H * 0.70 - rise,
                 H * 0.16, 0.010, 0.020, 0.020);
            line(cx - W * 0.072, H * 0.66 - rise,
                 cx - W * 0.052, H * 0.58 - rise,
                 3, 0.24, 0.39, 0.31);
            line(cx + W * 0.072, H * 0.66 - rise,
                 cx + W * 0.052, H * 0.58 - rise,
                 3, 0.24, 0.39, 0.31);
            line(cx - W * 0.15, H * 0.70 - rise,
                 cx - W * 0.25, H * 0.76 - rise,
                 3, 0.20, 0.34, 0.28);
            line(cx + W * 0.15, H * 0.70 - rise,
                 cx + W * 0.25, H * 0.76 - rise,
                 3, 0.20, 0.34, 0.28);
            for (int i = 0; i < 8; ++i) {
                const double x = cx - W * 0.09 + i * W * 0.026;
                const double y = H * 0.78 - rise + H * (0.02 * (i % 3));
                line(x, y, x + std::sin(i * 2.0 + t * 4.0) * 2,
                     y + H * 0.08, 1.5, 0.19, 0.33, 0.29);
            }
            waterRipples(cx, H * 0.80, t, 5);
            beam(W * 0.50, H * 0.02, H * 0.76, W * 0.24,
                 0.17, 0.68, 0.43, 0.18, 0.0);
            break;
        }
        }
    }
};


bool parseInt(const char* text, int& value) {
    if (!text || *text == '\0') return false;
    char* end = nullptr;
    const long parsed = std::strtol(text, &end, 10);
    if (end == text || *end != '\0' || parsed < 0 || parsed > 1000000)
        return false;
    value = static_cast<int>(parsed);
    return true;
}
} // namespace


int main(int argc, char** argv) {
    if (argc != 7) {
        std::fprintf(stderr, "usage: render SHOT WIDTH HEIGHT TOTAL FIRST COUNT\n");
        return 2;
    }


    int shot = 0;
    const std::string_view name(argv[1]);
    if      (name == "S16") shot = 16;
    else if (name == "S17") shot = 17;
    else if (name == "S18") shot = 18;
    else if (name == "S19") shot = 19;
    else if (name == "S20") shot = 20;
    else if (name == "S21") shot = 21;
    else if (name == "S22") shot = 22;
    else if (name == "S23") shot = 23;
    else if (name == "S24") shot = 24;
    else if (name == "S25") shot = 25;
    else if (name == "S26") shot = 26;
    else if (name == "S27") shot = 27;
    else {
        std::fprintf(stderr, "unknown shot name\n");
        return 2;
    }


    int width, height, total, first, count;
    if (!parseInt(argv[2], width) || !parseInt(argv[3], height) ||
        !parseInt(argv[4], total) || !parseInt(argv[5], first) ||
        !parseInt(argv[6], count) || width <= 0 || height <= 0 ||
        total <= 0 || first > total || count > total - first ||
        static_cast<std::uint64_t>(width) * height > 100000000ULL) {
        std::fprintf(stderr, "bad arguments\n");
        return 2;
    }


    Renderer renderer(width, height);
    const std::size_t bytes = renderer.rgb.size();
    for (int i = first; i < first + count; ++i) {
        const double t = total <= 1 ? 0.0 :
            std::clamp(static_cast<double>(i) / (total - 1), 0.0, 1.0);
        renderer.draw(shot, t);
        if (std::fwrite(renderer.rgb.data(), 1, bytes, stdout) != bytes) {
            std::fprintf(stderr, "stdout write failed\n");
            return 1;
        }
    }
    return 0;
}