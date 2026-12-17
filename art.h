static void disc(double x, double y, double r, NSColor *c) {
  [c setFill];
  [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x - r, y - r, 2 * r, 2 * r)] fill];
}
static void stroke(NSBezierPath *p, NSColor *c, double w) {
  [c setStroke];
  p.lineWidth = w;
  [p stroke];
}
#import "collection.h"
#import "motion.h"
static void art(NSString *s, double t, double w, NSColor *c) {
#define IS(x) [s isEqual:@x]
#define AL(x) [c colorWithAlphaComponent:(x)]
  double m = w / 2;
  if (scene(s, t, w, 30, .5, c))
    return;
  if (IS("city")) {
    town(t, w);
    return;
  }
  if (IS("island")) {
    island(t, w);
    return;
  }
  if (IS("silk") || IS("topo") || IS("velvet")) {
    int n = IS("silk") ? 3 : IS("topo") ? 6 : 9;
    for (int j = 0; j < n; j++) {
      NSBezierPath *p = [NSBezierPath bezierPath];
      for (int x = 0; x < w; x += 2) {
        double u = x / w, a = sin(u * M_PI);
        double y = 15 + a * (IS("topo")     ? (j - 2.5) * 3 + 3 * sin(16 * u + t + j * .45)
                             : IS("velvet") ? 11 * sin(8 * u + t + j * .24) * cos(3 * u - t * .6)
                                            : 9 * sin(13 * u + t * 1.35 + j * 1.2) * cos(3 * u + t * .65));
        if (!x)
          [p moveToPoint:NSMakePoint(x, y)];
        else
          [p lineToPoint:NSMakePoint(x, y)];
      }
      stroke(p, AL(.95 - j * .7 / n), j == 0 ? 1.3 : .7);
    }
  } else if (IS("moon") || IS("stars") || IS("snow") || IS("sparks") || IS("petals")) {
    for (int i = 1; i <= w / 9; i++) {
      double x = fmod(i * 113.31 + t * (IS("stars") ? 1 : 6) * (1 + i % 3), w),
             y = fmod(i * 17.3 + t * (IS("snow")     ? 4
                                      : IS("petals") ? 2
                                                     : 0),
                      30);
      double r = IS("petals") ? 2.3 : IS("snow") ? 1.3 : IS("sparks") ? 1.7 : .9;
      disc(x, y, r * (.75 + .22 * sin(t + i)), AL(.55 + .4 * sin(i * 8 + t * 1.4)));
      if (IS("petals"))
        disc(x + 2, y - 1, 1.3, AL(.5));
    }
    if (IS("moon")) {
      disc(m, 15, 12, c);
      disc(m + 6 + 4 * sin(t * .4), 12, 11, NSColor.blackColor);
    }
  } else if (IS("orbit") || IS("breath") || IS("reels")) {
    for (int j = 0; j < (IS("reels") ? 2 : 1); j++) {
      double x = m + (IS("reels") ? (j ? 36 : -36) : 0), r = IS("breath") ? 9 - 5 * cos(t * M_PI / 4) : 12,
             rx = IS("orbit") ? w * .29 : r;
      stroke([NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x - rx, 15 - r, 2 * rx, r * 2)], AL(.75), 1);
      disc(x, 15, IS("reels") ? 2 : r * .58, AL(.85));
      if (IS("reels")) {
        for (int k = 0; k < 5; k++)
          disc(x + 7 * cos(t + k * 1.2566), 15 + 7 * sin(t + k * 1.2566), 2, c);
      }
      if (IS("orbit"))
        for (int k = 0; k < 2; k++)
          disc(x + rx * cos(t + k * M_PI), 15 + r * sin(t + k * M_PI), 2.6, c);
    }
  } else if (IS("ecg") || IS("signal")) {
    double center = fmod(t * .28, 1) * w;
    NSBezierPath *p = [NSBezierPath bezierPath];
    [p moveToPoint:NSMakePoint(0, 15)];
    for (int i = 0; i < w; i++) {
      double d = i - center;
      [p lineToPoint:NSMakePoint(i, 15 + 12 * exp(-d * d / 200) * sin(d * .32))];
    }
    stroke(p, c, 1.2);
    disc(center, 15, 2, c);
    if (IS("signal"))
      for (int x = 0; x < w; x += 8) {
        [AL(.25) setFill];
        NSRectFill(NSMakeRect(x, 5, 1, 20));
      }
  } else if (IS("sunset")) {
    disc(m, 12 + 5 * sin(t * .52), 11, c);
    for (int i = 0; i < w; i++) {
      double y = 9 + 3 * sin(i * .04) + 2 * cos(i * .075 + t * .3);
      [NSColor.blackColor setFill];
      NSRectFill(NSMakeRect(i, 30 - y, 1, y));
      [AL(.65) setFill];
      NSRectFill(NSMakeRect(i, 30 - y, 1, 1));
    }
  } else if (IS("prism")) {
    for (int i = 0; i < 7; i++) {
      NSBezierPath *p = [NSBezierPath bezierPath];
      [p moveToPoint:NSMakePoint(0, 15)];
      [p lineToPoint:NSMakePoint(m, 15)];
      [p lineToPoint:NSMakePoint(w, 15 + (i - 3) * (3 + .9 * sin(t)))];
      stroke(p, [NSColor colorWithHue:i * .115 saturation:.68 brightness:1 alpha:.82], 1);
    }
  } else if (IS("pixel")) {
    int x = fmod(t * 34, w + 30) - 25;
    [c setFill];
    for (int i = 0; i < w; i += 10)
      NSRectFill(NSMakeRect(i, 26, 3, 1));
    int bits[] = {66, 102, 126, 219, 255, 126, 66};
    for (int j = 0; j < 7; j++)
      for (int i = 0; i < 8; i++)
        if (bits[j] & (1 << i))
          NSRectFill(NSMakeRect(x + i * 3, 3 + j * 3 + (j == 6 ? (int)(t * 6 + i) % 2 * 2 : 0), 3, 3));
  } else
    for (int i = 0; i < w; i += 6) {
      double h = 3 + 20 * pow(.5 + .5 * sin(i * .11 + t * 4) * cos(i * .03 + t), 2);
      [c setFill];
      NSRectFill(NSMakeRect(i, 15 - h / 2, 3, h));
    }
#undef IS
#undef AL
}
@interface Rail : NSSliderCell
@property BOOL precise;
@property NSColor *tint;
@end
@implementation Rail
- (void)drawBarInside:(NSRect)f flipped:(BOOL)flip {
  if (self.precise) {
    double percent = (self.doubleValue - self.minValue) / MAX(.001, self.maxValue - self.minValue);
    int ticks = MAX(8, floor(f.size.width / 6));
    for (int i = 0; i < ticks; i++) {
      CGFloat height = i % 5 == 0 ? 13 : 7;
      CGFloat x = NSMinX(f) + (i + .5) * NSWidth(f) / ticks;
      [(i + .5 <= percent * ticks ? self.tint : [NSColor colorWithWhite:.25 alpha:1]) setFill];
      [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x - 1, NSMidY(f) - height / 2, 2, height)
                                       xRadius:1
                                       yRadius:1] fill];
    }
    return;
  }
  f.origin.y = NSMidY(f) - 1.75;
  f.size.height = 3.5;
  [[NSColor colorWithWhite:.21 alpha:1] setFill];
  [[NSBezierPath bezierPathWithRoundedRect:f xRadius:2 yRadius:2] fill];
  f.size.width *= self.doubleValue;
  [self.tint setFill];
  [[NSBezierPath bezierPathWithRoundedRect:f xRadius:2 yRadius:2] fill];
}
- (void)drawKnob:(NSRect)f {
  if (self.precise) {
    [NSColor.blackColor setFill];
    NSRectFill(NSMakeRect(NSMidX(f) - 4, NSMidY(f) - 10, 8, 20));
    [NSColor.whiteColor setFill];
    [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(NSMidX(f) - 2, NSMidY(f) - 10, 4, 20)
                                     xRadius:2
                                     yRadius:2] fill];
    return;
  }
  disc(NSMidX(f), NSMidY(f), 6, [self.tint colorWithAlphaComponent:.3]);
  disc(NSMidX(f), NSMidY(f), 3.7, NSColor.whiteColor);
}
@end

@interface Instrument : Rail
@property NSString *mode;
@property double phase;
@end
@implementation Instrument
- (void)drawKnob:(NSRect)f {
}
- (void)drawBarInside:(NSRect)frame flipped:(BOOL)flipped {
  double w = self.controlView.bounds.size.width, h = self.controlView.bounds.size.height, m = h / 2,
         t = self.phase;
  double start = 9, end = w - 9, len = end - start,
         v = (self.doubleValue - self.minValue) / (self.maxValue - self.minValue), x = start + len * v;
  NSString *k = self.mode;
  BOOL light = [k hasPrefix:@"sun"];
  NSColor *c = light ? rgb(@"FFCC76") : [k isEqual:@"soundHalo"] ? rgb(@"94E6FF") : self.tint;
#define M(x) [k hasSuffix:@x]
#define F(x) [c colorWithAlphaComponent:(x)]
  [NSGraphicsContext saveGraphicsState];
  NSRectClip(self.controlView.bounds);
  if (scene(k, t, w, h, v, self.tint)) {
  } else if (M("Crystal") || M("Aurora") || M("Gem") || M("Ocean") || M("Dust") || M("Line")) {
    collectionSlider(k, t, w, h, v, self.tint);
  } else if (M("Ticks") || M("Blocks")) {
    int n = MAX(10, (int)(len / (M("Ticks") ? 6 : 9)));
    double step = len / n;
    for (int i = 0; i <= n; i++) {
      double a = start + i * step, z = fabs(a - x), width = M("Ticks") ? 1.4 : 5;
      double height = M("Ticks") ? (i % 5 == 0 ? 16 : 8) : 6 + 9 * i / n + 8 * exp(-z * z / 220);
      [F(a <= x ? .98 : .23) setFill];
      [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(a - width / 2, m - height / 2, width, height)
                                       xRadius:width / 2
                                       yRadius:width / 2] fill];
    }
    if (M("Ticks")) {
      [NSColor.blackColor setFill];
      [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x - 19, m - 10, 38, 20) xRadius:6 yRadius:6] fill];
      NSString *text = [NSString stringWithFormat:@"%.0f", self.doubleValue * 100];
      NSDictionary *attr = @{
        NSFontAttributeName : [NSFont monospacedDigitSystemFontOfSize:13 weight:700. / 1000],
        NSForegroundColorAttributeName : c
      };
      [text drawAtPoint:NSMakePoint(x - [text sizeWithAttributes:attr].width / 2, m - 8) withAttributes:attr];
    }
  } else if (M("Dawn") || M("Arc")) {
    double cy = m + 4 * cos(v * M_PI);
    for (int j = 4; j >= 1; j--)
      disc(x, cy, 6 + j * 2, F(.05));
    disc(x, cy, 6.4, c);
    for (int i = 0; i < len; i += 2) {
      double a = start + i, z = fabs(a - x),
             y = m + 7 + 2 * sin(i * .082 + t * .34) + 1.4 * cos(i * .147 - t * .35);
      if (M("Dawn"))
        y += 1.8 * sin(i * .31 + t * .27);
      [[NSColor.blackColor colorWithAlphaComponent:.86] setFill];
      NSRectFill(NSMakeRect(a, y, 2, 12));
      [F((i <= len * v ? .85 : .22) * (.65 + .35 * exp(-z * z / 220))) setFill];
      NSRectFill(NSMakeRect(a, y, 2, 1.3));
    }
    [F(.24) setFill];
    NSRectFill(NSMakeRect(start, m, len, .65));
    [F(.78) setFill];
    NSRectFill(NSMakeRect(start, m, x - start, .8));
  } else if (M("Wave") || M("Pearl")) {
    for (int j = 0; j < 4; j++) {
      NSBezierPath *p = [NSBezierPath bezierPath];
      [p moveToPoint:NSMakePoint(start, m)];
      for (int i = 0; i < len; i += 2) {
        double a = i + start, z = x - a;
        double height = M("Wave") ? (1.1 + 10 * exp(-z * z / 5800)) * cos(i * .027 - t * 1.6)
                                  : 9 * sin(i * M_PI / len) * (.5 + .5 * cos(i * .027 + t * .8));
        double y = m + sin(i * (M("Wave") ? .098 : .035) + t * 1.7 + j * .85) * height;
        [p lineToPoint:NSMakePoint(a, y)];
      }
      stroke(p, F(.19 + j * .15), 1);
    }
    [F(.3) setFill];
    NSRectFill(NSMakeRect(start, m, x - start, 1));
    [NSColor.whiteColor setFill];
    NSRectFill(NSMakeRect(x - .65, 2, 1.3, h - 4));
    disc(x, m, 5, c);
    disc(x - 1, m - 1, 2.4, NSColor.whiteColor);
  } else {
    [F(.24) setFill];
    NSRectFill(NSMakeRect(start, m - 1, len, 2));
    for (int i = 0; i < x - start; i += 2) {
      double z = x - i - start, alpha = .27 + .7 * exp(-z / 66), y = M("Glow") ? 1 + 4 * exp(-z / 78) : 1.4;
      [F(alpha) setFill];
      NSRectFill(NSMakeRect(i + start, m - y, 2, 2 * y));
      if (!M("Halo") && z < 100) {
        [F(alpha * .28) setFill];
        NSRectFill(NSMakeRect(i + start, m - y - 2, 2, 2 * y + 4));
      }
    }
    if (M("Halo")) {
      disc(x, m, 10, NSColor.blackColor);
      stroke([NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x - 8, m - 8, 16, 16)], c, 1.6);
      disc(x + 8 * cos(t), m + 8 * sin(t), 1.9, NSColor.whiteColor);
    } else {
      for (int j = 4; j >= 0; j--)
        disc(x, m, 5 + j * 1.6, F(.14));
      disc(x, m, 5, c);
      disc(x, m, 2.8, NSColor.whiteColor);
    }
  }
  [NSGraphicsContext restoreGraphicsState];
#undef M
#undef F
}
@end
