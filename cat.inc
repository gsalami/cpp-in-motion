// Six-second coda. Coordinates are in full-resolution pixels.
Pixels cat(double t) {
  Canvas g;
  auto c = g.c;
  const int green = 0x60ff83, mint = 0xcaff99, shadow = 0x14ba71,
            black = 0x061b24, pink = 0xff8890;
  double rise = s((t - .35) / .64),
         lift = s((t - 2.36) / .34) - s((t - 3.45) / .57);
  double x = 130 + 1170 * s(t / 2.7),
         y = 570 - 220 * sin(t * 3.5) * (1 - s((t - 1.8) / .9)) -
             90 * s((t - 2) / .7);
  g.dot(960, 580, 740, 0x086342, .48 * rise);
  cairo_surface_mark_dirty(g.surf);
  cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
  cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
  auto oval = [&](double a, double b, double w, double h, int color) {
    cairo_save(c);
    cairo_translate(c, a, b);
    cairo_scale(c, w, h);
    cairo_arc(c, 0, 0, 1, 0, tau);
    g.ink(color, 1);
    cairo_fill(c);
    cairo_restore(c);
  };
  auto stroke = [&](int color, double w) {
    g.ink(color, 1);
    cairo_set_line_width(c, w);
    cairo_stroke(c);
  };
  auto fill = [&](int color) {
    g.ink(color, 1);
    cairo_fill(c);
  };
  auto M = [&](double a, double b) { cairo_move_to(c, a, b); };
  auto L = [&](double a, double b) { cairo_line_to(c, a, b); };
  auto C = [&](double a, double b, double d, double e, double f, double h) {
    cairo_curve_to(c, a, b, d, e, f, h);
  };
  cairo_translate(c, 940, 870 + 900 * (1 - rise) - 24 * sin(rise * 3.14159));
  oval(0, 0, 390, 27, black);
  double wag = sin(4 * t);
  M(-75, -60);
  C(-475, 30, -480, -160, -454 + 62 * wag, -253);
  C(-423 + 83 * wag, -365, -505 + 112 * wag, -395, -534 + 120 * wag, -359);
  stroke(shadow, 66);
  oval(-534 + 120 * wag, -359, 33, 33, mint);
  oval(-24, -158, 218, 161, shadow);
  oval(0, -202, 167, 193, green);
  oval(0, -157, 93, 117, mint);
  oval(-159, -32, 91, 39, green);
  auto paw = [&](double a, double b) {
    M(a - 13, -196);
    C(a + 25, -112, a + 34, b - 4, a, b);
    stroke(green, 86);
    oval(a, b, 62, 40, green);
    for (int j : {-1, 1})
      g.line(a + j * 17, b + 31, a + j * 15, b + 15, shadow, 1, 6);
  };
  paw(-78, -31);
  cairo_save(c);
  cairo_translate(c, 0, -418 + 6 * sin(4 * t));
  cairo_rotate(c, .13 * sin(2 * t) - .19 * lift);
  M(-210, -39);
  L(-212, -221);
  C(-213, -237, -203, -242, -190, -234);
  L(-72, -141);
  C(-35, -151, 35, -151, 72, -141);
  L(190, -234);
  C(203, -242, 213, -237, 212, -221);
  L(210, -39);
  C(282, 193, -282, 193, -210, -39);
  fill(green);
  for (int j : {-1, 1}) {
    M(j * 183, -177);
    L(j * 183, -90);
    L(j * 114, -122);
    fill(shadow);
    double blink =
        1 - .98 * max(s(1 - abs(t - 1.65) / .15), s(1 - abs(t - 4.7) / .18));
    double a = j * 91;
    oval(a, -7, 62, 67 * blink, black);
    if (blink > .12) {
      double dx = 22 * tanh((x - 940) / 280) * (1 - s(t - 3));
      oval(a + dx, -7, 31, 50 * blink, 0xffed76);
      oval(a + dx, -7, 11, 41 * blink, black);
      oval(a + dx - 10, -7 - 20 * blink, 8, 8 * blink, white);
    }
    for (int k : {-1, 1})
      g.line(j * 162, 47 + k * 11, j * 278, 53 + k * 33, mint, 1, 6);
    M(0, 49);
    C(0, 78, j * 36, 82, j * 49, 58);
    stroke(black, 7);
  }
  M(-17, 34);
  L(17, 34);
  L(0, 52);
  cairo_close_path(c);
  fill(black);
  cairo_restore(c);
  double px = 89 + 271 * lift, py = -31 - 359 * lift;
  M(104, -205);
  C(135 + 160 * lift, -135, px, py + 76, px, py);
  stroke(green, 87);
  oval(px, py, 59, 53, green);
  if (lift > .03) {
    oval(px, py + 9, 28 * lift, 21 * lift, pink);
    for (int i = -1; i < 2; i++)
      oval(px + i * 28, py - 24 + 7 * abs(i), 10 * lift, 12 * lift, pink);
  }
  double hit = (t - 2.7) / .42;
  if (hit > 0 && hit < 1)
    for (int i = 0; i < 12; i++) {
      double a = tau * i / 12;
      oval(px + cos(a) * 150 * sqrt(hit), py + sin(a) * 150 * sqrt(hit),
           10 * (1 - hit), 10 * (1 - hit), i % 2 ? hot : white);
    }
  cairo_identity_matrix(c);
  cairo_surface_flush(g.surf);
  g.star(x, y, 19, 1 - s((t - 2.72) / .12));
  cairo_surface_mark_dirty(g.surf);
  g.ink(0x050911, s((t - 5.45) / .55));
  cairo_paint(c);
  cairo_surface_flush(g.surf);
  return std::move(g.buf);
}
