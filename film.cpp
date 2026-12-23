#include <algorithm>
#include <cairo.h>
#include <cmath>
#include <cstdio>
#include <future>
#include <random>
#include <string>
#include <vector>
using namespace std;
constexpr int W = 1920, H = 1080, N = 12000, F = 60, D = 90;
constexpr double tau = 6.283185307;
double sat(double x) { return clamp(x, 0., 1.); }
double s(double x) {
  x = sat(x);
  return x * x * (3 - 2 * x);
}
double frac(double x) { return x - floor(x); }
struct P {
  double x, y, z;
  P operator+(P b) const { return {x + b.x, y + b.y, z + b.z}; }
  P operator-(P b) const { return {x - b.x, y - b.y, z - b.z}; }
  P operator*(double k) const { return {x * k, y * k, z * k}; }
  void operator+=(P b) { *this = *this + b; }
  P rot(double a) const {
    return {x * cos(a) - z * sin(a), y, x * sin(a) + z * cos(a)};
  }
  P roll(double a) const {
    return {x * cos(a) - y * sin(a), x * sin(a) + y * cos(a), z};
  }
};
P mix(P a, P b, double k) { return a + (b - a) * s(k); }
using Pixels = vector<unsigned>;
const int ice = 0x71ebff, hot = 0xff702f, white = 0xf4faff;
struct Canvas {
  Pixels buf = Pixels(W * H, 0xff050911);
  cairo_surface_t *surf = cairo_image_surface_create_for_data(
      (unsigned char *)buf.data(), CAIRO_FORMAT_RGB24, W, H, W * 4);
  cairo_t *c = cairo_create(surf);
  ~Canvas() {
    cairo_destroy(c);
    cairo_surface_destroy(surf);
  }
  void ink(int col, double a) {
    cairo_set_source_rgba(c, (col >> 16) / 255., (col >> 8 & 255) / 255.,
                          (col & 255) / 255., sat(a));
  }
  void label(string m, double x, double y, double size, int col = white,
             double a = 1, bool mono = false, bool center = false) {
    cairo_select_font_face(
        c, mono ? "Menlo" : "Helvetica Neue", CAIRO_FONT_SLANT_NORMAL,
        mono ? CAIRO_FONT_WEIGHT_NORMAL : CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(c, size);
    cairo_text_extents_t e;
    cairo_text_extents(c, m.c_str(), &e);
    ink(col, a);
    cairo_move_to(c, x - (center ? e.x_bearing + e.width / 2 : 0), y);
    cairo_show_text(c, m.c_str());
  }
  void line(double x, double y, double u, double v, int col, double a,
            double w = 2) {
    ink(col, a);
    cairo_set_line_width(c, w);
    cairo_move_to(c, x, y);
    cairo_line_to(c, u, v);
    cairo_stroke(c);
  }
  void dot(double x, double y, double r, int col, double a) {
    if (a < .002 || x < -r || x >= W + r || y < -r || y >= H + r)
      return;
    double k = 1 / (r * r);
    for (int j = max(0, int(y - r)); j <= min(H - 1, int(y + r)); j++) {
      double dy = (j - y) * (j - y) * k;
      for (int i = max(0, int(x - r)); i <= min(W - 1, int(x + r)); i++) {
        double h = 1 - dy - (i - x) * (i - x) * k;
        if (h <= 0)
          continue;
        double f = a * h * h;
        auto &p = buf[j * W + i];
        p = 0xff000000 | (min(255, int((p & 255) + (col & 255) * f))) |
            (min(255, int((p >> 8 & 255) + (col >> 8 & 255) * f)) << 8) |
            (min(255, int((p >> 16 & 255) + (col >> 16) * f)) << 16);
      }
    }
  }
  void star(double x, double y, double r, double a = 1) {
    dot(x, y, 12 * r, hot, .18 * a);
    dot(x, y, 4 * r, hot, .6 * a);
    dot(x, y, r * 1.6, hot, 3 * a);
    dot(x, y, r, white, 4 * a);
  }
};
P logo[N], randoms[N];
// Rasterize the letters once and sample their interior with a fixed seed.
void init() {
  Canvas b;
  b.label("C++", 960, 740, 590, white, 1, false, true);
  vector<P> pts;
  mt19937 rng(42);
  uniform_real_distribution<> u(-1, 1);
  for (int j = 0; j < H; j += 2)
    for (int i = 0; i < W; i += 2)
      if ((b.buf[j * W + i] & 255) > 140)
        pts.push_back({i - 960., j - 540., u(rng) * 32});
  shuffle(pts.begin(), pts.end(), rng);
  for (int i = 0; i < N; i++) {
    logo[i] = pts[i % pts.size()];
    randoms[i] = {u(rng), u(rng), u(rng)};
  }
}
P path(int i, double t) {
  auto q = randoms[i];
  double u = tau * (i % 400) / 400., v = tau * (i / 400) / 30.;
  P p = {-2, 0, 0};
  if (t < 6.4)
    return p;
  double a = u + .55 * t, b = v + 5 * a + t;
  double r = 326 + 141 * cos(3 * a) + 76 * cos(b);
  P knot = P{r * cos(2 * a), r * sin(2 * a), 195 * sin(3 * a) + 75 * sin(b)}
               .rot(1.1 * sin(.58 * t))
               .roll(.28 * t);
  P burst = q * (720 + 250 * q.z);
  p = mix(p, burst, (t - 6.4 - .25 * q.x) / 1.45);
  p = mix(p, knot, (t - 7.65 - .4 * q.y) / 2.35);
  p = mix(p, logo[i].rot(.21 * sin(t * 2)), (t - 12.8 - .29 * q.z) / 1.65);
  if (t < 16)
    return p;
  double h = sin(3 * u + t * 2 + v * .45);
  P wave = {u * 292 - 910, 190 * h + 9 * (i / 400) - 130, 160 * cos(v + t)};
  p = mix(p, wave.roll(-.23), (t - 16 - .4 * q.y) / 2);
  p = mix(p, {q.x * 950, 720 + 220 * q.y, 0}, (t - 21.4) / 1.65);
  if (t < 33)
    return p;
  double f = frac(q.x + .32 * t), l = (i % 41 - 20) * 14;
  P flow = {f * 2000 - 1000, l * (.16 + abs(f - .5) * 2.1), q.y * 110};
  p = mix(p, flow, (t - 33) / 1.25);
  P grid = {double(i % 150 - 75) * 10, double(i / 150 - 40) * 7, 0};
  p = mix(p, grid.rot(.52 * sin(t)).roll(-.22), (t - 38.3 - .32 * q.y) / 1.9);
  P mem = {double(i % 12) * 139 - 765 + q.x * 55,
           double(i / 12 % 4) * 118 - 152 + q.y * 42, q.z * 45};
  if (i % 48 < 8)
    mem.y -= 130 * s((t - 46.3 - .08 * (i % 8)) / 1.1);
  p = mix(p, mem, (t - 42.4 - .36 * q.z) / 1.8);
  if (t < 50)
    return p;
  double z = frac((i / 150) / 80. - t * .21), x = (i % 150 - 75) * 17.;
  P land = {x,
            180 + 130 * sin(.006 * x + z * 8 + t) +
                85 * cos(x * .012 - z * 20 + t) + 35 * sin(x * .027 + z * 32) -
                .17 * abs(x),
            z * 1850 - 900};
  p = mix(p, land.roll(.12 * sin(t)), (t - 50.4 - q.y * .3) / 1.8);
  p = mix(p, knot, (t - 54.9 - .35 * q.x) / 1.9);
  p = mix(p, logo[i].rot(.48 * sin((t - 61) * .87) * s((63 - t) / 2)),
          (t - 58.9 - .6 * q.z) / 2.45);
  return p;
}
// Map narration cues in seconds to the choreography.
double timeline(double sec) {
  double times[] = {0,    8.3, 11.1, 13.6, 16.2, 24,   27.4, 32, 35,
                    40.5, 47,  51,   55,   63,   69.8, 76,   84},
         scene[] = {0,  6.4,  10,   12.8, 16,   22, 24.4, 28, 30,
                    33, 38.3, 42.4, 46,   50.4, 55, 61,   66};
  for (int i = 1; i < 17; i++)
    if (sec <= times[i])
      return scene[i - 1] + (scene[i] - scene[i - 1]) * (sec - times[i - 1]) /
                                (times[i] - times[i - 1]);
  return 66;
}
#include "cat.inc"
Pixels frame(double sec) {
  if (sec >= 84)
    return cat(sec - 84);
  double t = timeline(sec);
  Canvas g;
  double fade = s(t * 2) * s((66 - t) / 1.5);
  g.dot(1150, 530, 1040, 0x123558, .31 * fade);
  g.dot(400, 840, 760, 0x153050, .19 * fade);
  for (int i = 0; i < 1500; i++) {
    auto q = randoms[i];
    g.dot(frac(q.x + t * .003) * W, frac(q.y + t * .004) * H, 1.85, ice,
          (.19 + .16 * sin(q.z * 60 + t)) * fade);
  }
  if (t >= 6.17 && (t < 23.2 || t > 33)) {
    // Reconstruct the previous frame so frames can render in parallel.
    vector<P> positions(N);
    for (int i = 0; i < N; i++) {
      double dt = 1. / F;
      P &position = positions[i];
      position = path(i, timeline(sec - dt));
      P velocity = (path(i, t) - position) * (1 / dt);
      position += velocity * dt;
    }
    for (int i = 0; i < N; i++) {
      auto [x, y, z] = positions[i];
      double k = 1450 / (1450 + z);
      x = 960 + x * k;
      y = 540 + y * k;
      double power = fade * s((t - 6.17) / .8) *
                     (1 - s((t - 21.6) / 1.3) + s((t - 33) / 1.5));
      if (t > 33 && t < 38.7)
        power *= .57;
      bool orange = (i / 400 % 7 == 0 || i % 71 == 0);
      if (t > 41 && t < 51)
        orange = i % 48 < 8;
      int col = orange ? hot : (i % 5 == 0 ? white : ice);
      double radius = clamp(k * 2.25 + randoms[i].x * .85, 1.25, 7.);
      g.dot(x, y, radius * 4.7, col, .071 * power * k);
      g.dot(x, y, radius, col, 1.45 * power * k);
    }
  }
  cairo_surface_mark_dirty(g.surf);
  auto title = [&](string m, double y, double sz, double alpha, int col = white,
                   bool mono = false) {
    g.label(m, 960, y, sz, col, alpha, mono, true);
  };
  if (t < 7) {
    double x = 580 + 378 * sat((sec - 3.2) / 3), a = s((6.8 - t) / .7) * fade;
    g.line(330, 540, 1590, 540, ice, .3 * a);
    for (int j = 0; j < 21; j++)
      g.line(330 + 63 * j, 530, 330 + 63 * j, 550, ice, .5 * a);
    g.label("Position", x - 74, 465, 40, white, a * s(t - 1.3));
    g.line(x, 660, x + 340, 660, hot, a * s(t - 2.4), 4);
    for (int k : {-1, 1})
      g.line(x + 340, 660, x + 316, 660 + 14 * k, hot, a * s(t - 2.4), 4);
    g.label("2 m/s", x, 745, 40, hot, a * s(t - 2.4));
    g.star(x, 540, 17, a);
    g.label("6 m", 738, 610, 50, hot, a * s(sec - 5.6));
  }
  if (t > 7 && t < 13)
    g.label("12 000", 108, 995, 63, white, s(t - 7) * s(12.5 - t), true);
  if (t > 14 && t < 18)
    title("PROGRAMMIERSPRACHE", 930, 34, s(t - 14) * s(18 - t), ice, true);
  if (t >= 22 && t < 34) {
    double a = s((t - 22) * 1.5) * s((33.8 - t) * 1.7);
    title("position += velocity * dt;", 358, 94, a, white, true);
    double b = s(t - 24.4) * s(29 - t) * a;
    g.line(903, 399, 1633, 399, hot, b, 6);
    g.label("Strecke", 1185, 473, 46, hot, b);
    g.line(279, 399, 728, 399, ice, a * s(t - 28), 6);
    g.label("Position", 413, 473, 46, ice, a * s(t - 28));
    double k = s((t - 27.9) / 2.9);
    g.line(370, 731, 1550, 731, ice, .45 * a);
    for (int i = 0; i <= 10; i++)
      g.line(370 + 118 * i, 711, 370 + 118 * i, 751, ice, a * .5);
    g.line(370, 731, 370 + 708 * k, 731, hot, a, 5);
    g.label("2 m/s   ×   (1/60 s)   ≈   3.33 cm", 370, 858, 53, white,
            a * s(t - 25), true);
    g.star(370 + 708 * k, 731, 16, a);
  }
  if (t > 33 && t < 39) {
    double a = s((t - 33) * 2) * s((39 - t) * 2);
    title("Compiler", 353, 130, a);
    title("C++     →     01001000 10001001", 920, 53, a, ice, true);
  }
  if (t > 38.5 && t < 51.5) {
    double a = s(t - 38.5) * s(51.5 - t);
    g.label("Arbeitsspeicher", 134, 172, 73, white, a * s(46.9 - t));
    g.label("CPU-Cache", 134, 172, 73, hot, a * s(t - 46));
    if (t > 43)
      for (int i = 0; i < 12; i++)
        g.label("p[" + to_string(i) + "]", 195 + i * 139, 925, 30, white,
                a * s(t - 43), true, true);
  }
  if (sec > 64.5 && sec < 71)
    title("60 FPS    /    16.67 ms", 220, 56, s(sec - 63.5) * s(70 - sec),
          white, true);
  if (sec > 71)
    title(sec < 76 ? "60 FPS    /    16.67 ms" : "12 000 × 60 = 720 000", 920,
          56, fade * s(sec - 70), white, true);
  cairo_surface_flush(g.surf);
  return std::move(g.buf);
}
void score() {
  FILE *f = fopen("score90.raw", "wb");
  mt19937 gen(1);
  double noise = 0;
  for (int n = 0; n < 48000 * D; n++) {
    double t = n / 48000., beat = t / .6, b = frac(beat), v = 0;
    noise = .94 * noise + .06 * (2. * gen() / gen.max() - 1.);
    int notes[] = {0, 7, 12, 14, 19, 22, 26, 19}, roots[] = {0, -3, -5, -7};
    double root = 55 * exp2(roots[int(beat / 8) % 4] / 12.);
    for (int ch = 0; ch < 2; ch++) {
      v = .055 * sin(tau * root * t) * s(b * 15) * s((1 - b) * 6);
      for (int i = 0; i < 5; i++) {
        double a = (beat - i * .75 - .16 * ch) * .6;
        if (a < 0)
          continue;
        int j = int(a / .6);
        double freq = 220 * exp2(notes[j % 8] / 12.);
        double h = frac(a / .6) * .6 + i * .45;
        v += .037 * sin(tau * freq * h) * exp(-4 * h) * s(frac(a / .6) * 45) *
             s((1 - frac(a / .6)) * 35);
      }
      v += .06 * sin(tau * (39 * b + 2 * (1 - exp(-35 * b)))) * exp(-10 * b) *
           s(b * 200);
      for (double cut : {9., 14.8, 24.7, 41.5, 48., 56.7, 65., 71., 77.}) {
        double h = t - cut;
        v += noise * .19 * exp(-3 * abs(h));
        if (h > 0)
          v += .11 * sin(tau * (49 * h + 2 * (1 - exp(-24 * h)))) * exp(-3 * h);
      }
      float sample = v * s(t * 2) * s((D - t) / 2.6) * (.43 + .57 * s(t - 7));
      double hit = t - 86.7;
      if (hit > 0)
        sample += .11 * sin(tau * 880 * hit) * exp(-6 * hit);
      double m = t - 88.1;
      if (m > 0 && m < .65) {
        double phase = tau * (490 * m + 57 * sin(4.7 * m));
        sample += .085 * s(m * 16) * s((.65 - m) * 5) *
                  (sin(phase) + .32 * sin(phase * 2));
      }
      fwrite(&sample, 4, 1, f);
    }
  }
  fclose(f);
}
int main(int argc, char **argv) {
  init();
  bool tail = argc > 1 && string(argv[1]) == "tail";
  bool clip = argc > 1 && string(argv[1]) == "clip";
  if (argc > 1 && !tail && !clip) {
    auto p = frame(atof(argv[1]));
    fwrite(p.data(), 4, W * H, stdout);
    return 0;
  }
  if (!clip)
    score();
  int fps = clip ? 120 : F;
  int end = clip ? 16 * fps : D * fps;
  for (int n = clip ? 11 * fps : (tail ? 84 * fps : 0); n < end; n += 6) {
    vector<future<Pixels>> jobs;
    for (int i = n; i < min(n + 6, end); i++)
      jobs.emplace_back(async(launch::async, frame, i / double(fps)));
    for (auto &job : jobs) {
      auto p = job.get();
      fwrite(p.data(), 4, W * H, stdout);
    }
    if (n % 600 == 0)
      fprintf(stderr, "%d s\n", n / fps);
  }
}
