// RibbonBar collection 29-36. All dimensions are in Touch Bar points.
static double noise(unsigned i) {
  i += 0x9e3779b9;
  i ^= i >> 16;
  i *= 0x7feb352d;
  i ^= i >> 15;
  i *= 0x846ca68b;
  i ^= i >> 16;
  return (double)i / 4294967296.;
}
static void box(double x, double y, double w, double h, NSColor *color) {
  [color setFill];
  NSRectFill(NSMakeRect(x, y, w, h));
}
static void wash(NSBezierPath *path, NSArray *colors, double angle) {
  [[[NSGradient alloc] initWithColors:colors] drawInBezierPath:path angle:angle];
}
static void poly(double x, double y, double a, double b, double u, double v, NSColor *color) {
  NSBezierPath *p = [NSBezierPath bezierPath];
  [p moveToPoint:NSMakePoint(x, y)];
  [p lineToPoint:NSMakePoint(a, b)];
  [p lineToPoint:NSMakePoint(u, v)];
  [p closePath];
  [color setFill];
  [p fill];
}
static NSBezierPath *pill(double x, double y, double w, double h) {
  return [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x, y, w, h) xRadius:h / 2 yRadius:h / 2];
}
static void town(double t, double w) {
  wash([NSBezierPath bezierPathWithRect:NSMakeRect(0, 0, w, 30)],
       @[ rgb(@"080D33"), rgb(@"35206C"), rgb(@"B05580"), rgb(@"FFAF72") ], 90);
  for (int j = 0; j < 93; j++)
    disc(w * noise(j), 18 * noise(j + 120), .45,
         [NSColor.whiteColor colorWithAlphaComponent:.56 + .4 * sin(t + j)]);
  double moon = w * .76;
  disc(moon, 7, 4, rgb(@"FFE4A9"));
  disc(moon - 1.6, 5.4, 3.8, rgb(@"251949"));
  NSColor *warm = rgb(@"FFC372"), *pink = rgb(@"FF7D86"), *blue = rgb(@"ABC5FF");
  for (int layer = 0; layer < 3; layer++) {
    NSColor *shade = rgb(@[ @"422A62", @"1A1642", @"080A1D" ][layer]);
    for (int j = 0, x = 0; x < w; j++) {
      int k = layer * 320 + j, sz = 4 + noise(k) * 10, y = 9 + layer * 4 + noise(k + 36) * 9;
      box(x, y, sz, 30 - y, shade);
      if (j % 7 == 1) {
        box(x + 2, y - 2, 2, 2, shade);
        disc(x + 3, y - 2, .6, pink);
      }
      if (layer)
        for (int a = x + 1; a < x + sz - 1; a += 3)
          for (int b = y + 1; b < 28; b += 2) {
            double l = noise(a * 29 + b);
            if (l > .7 && sin(t * .72 + a * b) < .97)
              box(a, b, 1.3, .85, l > .92 ? blue : warm);
          }
      x += sz;
    }
  }
  double tower = w * .26;
  poly(tower - 3, 24, tower, 2, tower + 3, 24, warm);
  box(tower - 3, 8, 6, 2, pink);
  box(tower - 2.5, 10, 5, 1.5, NSColor.whiteColor);
  box(0, 27, w, 3, rgb(@"050612"));
  for (int i = 0; i < 6; i++)
    box(fmod(t * (11 + i) + i * 121, w), 27 + i % 2, 3, 1, i % 2 ? pink : warm);
}
static void island(double t, double w) {
  double a = MIN(175, w - 3), l = (w - a) / 2;
  NSBezierPath *b = pill(l, .8, a, 28);
  wash(b, @[ rgb(@"081A39"), rgb(@"010409"), rgb(@"071731") ], 0);
  stroke(b, rgb(@"498AF5"), .85);
  NSBezierPath *cover = [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(l + 10, 5, 20, 20)
                                                        xRadius:4
                                                        yRadius:4];
  wash(cover, @[ rgb(@"0B2461"), rgb(@"FD917D"), rgb(@"113154") ], 90);
  poly(l + 10, 21, l + 17, 12, l + 29, 21, rgb(@"0D1D40"));
  disc(l + 24, 10, 2, NSColor.whiteColor);
  for (int i = -12; i <= 12; i++) {
    double h = 1 + fabs(cos(t * 2 + i * 1.6)) * 14 * exp(-i * i * .017);
    box(w / 2 + i * 3, 15 - h / 2, 1.45, h, NSColor.whiteColor);
  }
  for (int i = 0; i < 3; i++)
    disc(l + a - 25 + 5 * i, 15, 1.45, NSColor.whiteColor);
}
static void collectionSlider(NSString *k, double t, double w, double h, double v, NSColor *ink) {
  double m = h * .5, x = 13 + (w - 26) * v;
  NSColor *white = NSColor.whiteColor;
  if ([k isEqual:@"soundCrystal"]) {
    double margin = 2, span = w - 2 * margin;
    // Extend the refractive rail to the thumb at either end.
    double lo = MIN(margin, x - 11), hi = MAX(w - margin, x + 11);
    NSBezierPath *body = pill(lo, m - 10, hi - lo, 20);
    wash(body, @[ rgb(@"A5BEDE"), rgb(@"263549"), rgb(@"080D18"), rgb(@"192238"), rgb(@"ACB6C5") ], 90);
    [NSGraphicsContext saveGraphicsState];
    [body addClip];
    for (int j = 0; j < 6; j++) {
      NSBezierPath *p = [NSBezierPath bezierPath];
      [p moveToPoint:NSMakePoint(lo, m)];
      for (int i = 0; i <= hi - lo; i += 4) {
        double a = lo + i;
        double y = m + sin(i / span * 11 + t * .46 + j * .14) * (5 + 4 * cos(i * .021 + t * .32));
        [p lineToPoint:NSMakePoint(a, y)];
      }
      stroke(p, [NSColor colorWithHue:j * .14 saturation:.53 brightness:1 alpha:.29], .95);
    }
    [NSGraphicsContext restoreGraphicsState];
    stroke(body, [white colorWithAlphaComponent:.77], .8);
    NSBezierPath *orb = pill(x - 12, m - 12, 24, 24);
    wash(orb, @[ rgb(@"FCFFFF"), rgb(@"537397"), rgb(@"0C1B38"), rgb(@"99CEFD"), white ], 54);
    stroke(orb, white, .9);
    disc(x - 4, m - 5, 2.1, white);
    disc(x + 5, m + 6, 1.35, white);
  } else if ([k isEqual:@"soundAurora"]) {
    CGContextRef ctx = NSGraphicsContext.currentContext.CGContext;
    for (int i = 0; i < w; i++) {
      double u = i / w, y = m + 5 * sin(14 * u + t * .53) + 2.4 * sin(30 * u - t * .6);
      double a = (.68 + .21 * sin(97 * u + t) + .11 * cos(259 * u - t) + .13 * noise(i)) * sin(M_PI * u);
      double z = .5 + .5 * tanh((u - .59) * 6), red = .06 + .42 * z * z, green = .98 - .78 * z,
             blue = .54 + .45 * z;
      for (int j = -16; j <= 9; j++) {
        double l = (j < 0 ? exp(j * .137) : exp(-j * .32)) * a;
        CGContextSetRGBFillColor(ctx, red, green, blue, MAX(0, l));
        CGContextFillRect(ctx, CGRectMake(i, floor(y) + j, 1, 1));
      }
    }
    disc(x, m, 5, [white colorWithAlphaComponent:.26]);
    disc(x, m, 2.5, white);
  } else if ([k isEqual:@"soundGem"]) {
    for (int j = 0; j <= 80; j++) {
      double a = 13 + j * (w - 26) / 80., height = j % 10 == 0 ? 11 : j % 5 == 0 ? 7 : 3;
      box(a, m - height / 2, .85, height, [white colorWithAlphaComponent:a < x ? .78 : .4]);
    }
    box(12, m - .45, x - 12, .9, white);
    double points[] = {-12, 0, -7, -9, 6, -9, 12, 0, 6, 9, -7, 9, -12, 0};
    for (int i = 0; i < 6; i++) {
      double b = .2 + .8 * pow(cos(i * 2.35 + t * .46), 4);
      poly(x, m, x + points[2 * i], m + points[2 * i + 1], x + points[2 * i + 2], m + points[2 * i + 3],
           [NSColor colorWithSRGBRed:b * .85 green:b * .94 blue:b alpha:1]);
    }
    stroke([NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x - 4, m - 4, 8, 8)],
           [white colorWithAlphaComponent:.6], .6);
    disc(x - 6, m - 8, 1.2, white);
  } else if ([k isEqual:@"sunOcean"]) {
    double peak = w * .22 + 12 * sin(.45 * t);
    for (int j = 0; j < 5; j++) {
      NSBezierPath *p = [NSBezierPath bezierPath];
      [p moveToPoint:NSMakePoint(0, h)];
      for (int i = 0; i < w; i += 2) {
        double z = (i - peak) / 49, crest = (16 - 2 * j) * exp(-z * z),
               y = h - 4 - crest + 1.6 * sin(i * .064 + t + j) + sin(i * .15 - t * 1.5 + j * .7);
        [p lineToPoint:NSMakePoint(i, y)];
      }
      [p lineToPoint:NSMakePoint(w, h)];
      [p closePath];
      wash(p, @[ rgb(@"96F8FF"), rgb(@"008596"), rgb(@"041829") ], 90);
      stroke(p, [white colorWithAlphaComponent:.52], .5);
    }
    for (int j = 0; j < 172; j++) {
      double f = fmod(t * .5 + noise(j), 1);
      disc(peak + noise(341 + j) * 30 - 15 + f * 46, h - 19 - 8 * sin(f * 3.14) + noise(j + 3) * 8, .55,
           [white colorWithAlphaComponent:1 - f]);
    }
    double y = m + 2 * sin(2 * t);
    box(x - 7, y + 3, 14, 1.6, white);
    poly(x - 1, y + 1, x - 1, y - 9, x - 7, y + 1, white);
    poly(x + 1, y - 7, x + 1, y + 1, x + 6, y + 1, white);
  } else if ([k isEqual:@"soundDust"]) {
    for (int j = 0; j < 1700; j++) {
      double r = noise(j + 200), a = 6.28 * noise(j + 500) + t * (.1 + r * .27);
      double u = x + cos(a) * (12 + pow(r, 2.4) * w * .77),
             y = m + sin(a) * (11 - 9 * r) + 4 * (noise(j) - .5);
      double f = .4 + .53 * pow(cos(j + t), 4);
      disc(u, y, .38 + .52 * noise(j + 11), [ink colorWithAlphaComponent:f]);
    }
    stroke(pill(x - 10, m - 10, 20, 20), ink, 1);
    disc(x + 10 * cos(t), m + 10 * sin(t), 1.6, white);
  } else {
    box(8, m - .6, w - 16, 1.2, rgb(@"36383B"));
    box(8, m - .6, x - 8, 1.2, white);
    for (int i = 0; i < 9; i++)
      disc(x, m, 10 - i, [white colorWithAlphaComponent:.055]);
    disc(x, m, 2.3, white);
  }
}
