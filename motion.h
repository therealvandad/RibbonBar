static double cpuFraction = .25;
static BOOL scene(NSString *k, double t, double w, double h, double v, NSColor *c) {
#define K(x) [k isEqual:@x]
#define alpha(x) [c colorWithAlphaComponent:MAX(0, MIN(1, (x)))]
  double x = 12 + v * (w - 24), m = h / 2;
  if (K("metal") || K("sunPorcelain") || K("precision") || K("dial")) {
    if (K("precision") || K("dial")) {
      for (int i = 0; i < 101; i++) {
        double a = 12 + i * (w - 24) / 100, b = i % 10 == 0 ? 13 : i % 5 == 0 ? 7 : 3;
        box(a, m - b / 2, .8, b, alpha(i <= v * 100 ? .94 : .34));
      }
    } else {
      BOOL warm = K("sunPorcelain");
      wash(pill(7, m - 5, w - 14, 10),
           warm ? @[ rgb(@"B99875"), rgb(@"FFF9DD"), rgb(@"EBDBCF") ]
                : @[ rgb(@"393F49"), rgb(@"D1DCE7"), rgb(@"545B68") ],
           90);
    }
    wash(pill(x - 11, m - 11, 22, 22), @[ c, rgb(@"393C44"), NSColor.whiteColor ], 145);
    if (K("dial"))
      disc(x + 7 * cos(v * 5 - 4), m + 7 * sin(v * 5 - 4), 2, c);
    else
      for (int i = -3; i <= 3; i++)
        box(x + i * 2, m - 5, .6, 10, alpha(.6));
  } else if (K("ghost") || K("conceal") || K("mono") || K("quiet")) {
    box(10, m - 1, w - 20, 2, alpha(K("conceal") ? .07 : .26));
    if (K("mono")) {
      box(10, m - 1, x - 10, 2, c);
      disc(x, m, 4, NSColor.whiteColor);
    } else
      disc(w / 2, m, K("conceal") ? 1.8 : 4, alpha(.52 + .3 * sin(t)));
  } else if (K("vortex") || K("galaxy") || K("space") || K("nova")) {
    if (K("nova"))
      x = w * .5;
    for (int i = 0; i < 365; i++) {
      double r = noise(i), q = 6.28 * noise(i + 70) + t * .4;
      if (K("galaxy"))
        q = 10 * r + i % 3 * 2.094 + t * .6 + noise(i + 50) * .5;
      if (K("nova") || K("space"))
        r = fmod(r + t * (K("nova") ? .51 : .18), 1);
      double rx = r * r * w * .65, ry = 12 * sqrt(r);
      if (K("vortex")) {
        rx = 13 + rx * .48;
        ry = 6 + ry * .47;
      }
      disc(x + rx * cos(q), m + ry * sin(q), .42 + .7 * r, alpha(.4 + .55 * cos(i + t)));
    }
    if (K("vortex")) {
      disc(x, m, 10, NSColor.blackColor);
      stroke(pill(x - 10, m - 10, 20, 20), c, 1);
    } else
      disc(x, m, 2.4, NSColor.whiteColor);
  } else if (K("lava") || K("mercury") || K("morph")) {
    box(12, m - .6, w - 24, 1.2, alpha(.34));
    if (K("lava"))
      for (int i = 0; i < 13; i++) {
        double a = fmod(noise(i) * w + t * (3 + i), w);
        disc(a, m + 6 * sin(i + t), 3 + 4 * noise(i + 42), alpha(.36));
      }
    double r = K("morph") ? 10 + 25 * v : K("mercury") ? 15 + 9 * sin(t) : 11;
    wash(pill(x - r, m - 10, 2 * r, 20), @[ NSColor.whiteColor, c, [c shadowWithLevel:.7] ], 90);
  } else if (K("sunFire") || K("garden") || K("drops")) {
    for (int i = 0; i < w; i += 4) {
      double z = noise(i), height = 4 + (K("sunFire") ? v : 1) * (10 + 6 * sin(i * .27 + t * 2) + 6 * z);
      if (K("drops")) {
        disc(i, fmod(20 * z + t * (6 + 8 * z), h), .82, alpha(.8));
        continue;
      }
      if (K("garden")) {
        box(i, h - height, 1, height, alpha(.25 + z * .55));
        disc(i + sin(t + i) * 1.5, h - height, 2, alpha(z));
      } else {
        poly(i - 3, h, i, h - height, i + 4, h, alpha(.52 + z * .39));
        box(i, h - height * .3, 4, height * .3, rgb(@"FFD76C"));
      }
    }
    if (K("drops"))
      stroke(pill(x - 12, m - 5, 24, 10), c, 1.2);
    if (K("sunFire"))
      disc(x, m, 4, NSColor.whiteColor);
  } else if (K("dayline")) {
    NSDateComponents *d = [NSCalendar.currentCalendar components:NSCalendarUnitHour | NSCalendarUnitMinute
                                                        fromDate:NSDate.date];
    x = w * (d.hour + d.minute / 60.) / 24;
    for (int i = 0; i < 96; i++)
      box(i * w / 96, m - (i % 4 ? 2 : 6), 1, i % 4 ? 4 : 12, alpha(i * w / 96 < x ? .9 : .32));
    disc(x, m, 5, c);
  } else if (K("dragon") || K("fish") || K("weather")) {
    for (int i = 0; i < 36; i++)
      disc(fmod(w * noise(i) + t * 5, w), noise(300 + i) * h, .8, alpha(.43));
    if (K("weather")) {
      disc(w * .65, 12, 8, rgb(@"FFCC72"));
      for (int i = 0; i < 7; i++) {
        double a = fmod(i * w / 7 + t * (i + 3), w);
        for (int j = 0; j < 4; j++)
          disc(a + j * 6, 17 + 2 * cos(j), 4 + j % 2, alpha(.62));
      }
    } else if (K("fish")) {
      for (int j = 0; j < 4; j++) {
        double a = j ? fmod(t * 22 + j * w * .29, w) : x, b = m + 6 * sin(t + j * 8);
        [j ? alpha(.6) : c setFill];
        [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(a - 7, b - 4, 14, 8)] fill];
        poly(a - 6, b, a - 11, b - 4, a - 11, b + 4, c);
        disc(a + 4, b - 1, 1, NSColor.blackColor);
      }
    } else {
      x = w * (.5 + .4 * sin(t * .4));
      for (int i = 0; i < 24; i++)
        disc(x - i * 2, m + 4 * sin(t * 4 + i * .35), 5 - i * .17, alpha(1 - i * .03));
      poly(x - 9, m, x - 24, m - 12 * cos(t * 5), x - 21, m + 1, c);
      disc(x + 2, m + 4 * sin(t * 4) - 1, 1.4, NSColor.blackColor);
      for (int i = 0; i < 13; i++)
        disc(x + 9 + i, m + 2 * sin(t * 8 + i), 1.2, alpha(.9 - i * .06));
    }
  } else if (K("radar") || K("vinyl") || K("momentum") || K("radial")) {
    if (K("radar"))
      x = w / 2;
    box(10, m - .5, w - 20, 1, alpha(.25));
    for (int i = 1; i <= 4; i++)
      stroke(pill(x - 3 * i, m - 3 * i, 6 * i, 6 * i), alpha(.6), .7);
    for (int i = 0; i < 18; i++) {
      double a = t * 2 - i * .18;
      disc(x + 11 * cos(a), m + 11 * sin(a), 1.4, alpha(1 - i * .05));
    }
    if (K("radial"))
      for (int i = -8; i <= 8; i++)
        box(x + i * 6, m - 10 * cos(i * .16), 1, 20 * cos(i * .16), alpha(.5));
    if (K("vinyl"))
      disc(x, m, 4, c);
  } else if (K("gravity") || K("pinch") || K("trail")) {
    for (int i = 12; i < w - 10; i += 9) {
      double z = fabs(i - x);
      disc(i, m, 1 + 7 * exp(-z / 25), alpha(.38 + .6 * exp(-z / 60)));
    }
    if (K("pinch"))
      disc(w - x, m, 5, c);
    if (K("trail"))
      for (int i = 0; i < 38; i++)
        disc(x - i * 2, m + 3 * sin(t * 3 + i * .2), 4 - i * .1, alpha(.8 - i * .02));
    disc(x, m, 3, c);
  } else if (K("electric") || K("heart") || K("silk2") || K("spring") || K("album") || K("dream")) {
    if (K("heart"))
      x = fmod(t * .32, 1) * w;
    for (int j = 0; j < (K("dream") || K("silk2") ? 5 : 1); j++) {
      NSBezierPath *p = [NSBezierPath bezierPath];
      [p moveToPoint:NSMakePoint(0, m)];
      for (int i = 0; i < w; i += 2) {
        double z = i - x, b = 10 * sin(i * .036 + t + j * .6) * cos(i * .013 - t * .67);
        if (K("electric"))
          b = (noise(i + (unsigned)(t * 8)) - .5) * 12;
        if (K("spring"))
          b = sin(i * .67) * MIN(1, MAX(0, (x - i) / 7)) * 7;
        if (K("heart"))
          b = sin(z * .3) * (5 + cpuFraction * 10) * exp(-z * z / 325);
        [p lineToPoint:NSMakePoint(i, m + b)];
      }
      stroke(p,
             K("album") || K("dream") ? [NSColor colorWithHue:fmod(.08 * j + t * .05, 1)
                                                   saturation:.68
                                                   brightness:1
                                                        alpha:.82]
                                      : alpha(1 - .15 * j),
             1);
    }
    if (!K("heart") && !K("dream"))
      disc(x, m, 4, NSColor.whiteColor);
  } else
    return NO;
  return YES;
#undef K
#undef alpha
}
