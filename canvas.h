// Coordinates are in Touch Bar points. Only the short transition/feedback window needs a frame timer.
@interface RBControlRail : NSSlider
@end
@implementation RBControlRail
- (void)drawRect:(NSRect)rect {
  if (!painted(self))
    [super drawRect:rect];
}
- (void)setNeedsDisplay:(BOOL)dirty {
  [super setNeedsDisplay:dirty];
  if (dirty && painted(self))
    self.superview.needsDisplay = YES;
}
@end
@interface RBRailIcon : NSImageView
@end
@implementation RBRailIcon
- (void)drawRect:(NSRect)rect {
  if (!painted(self))
    [super drawRect:rect];
}
@end
@implementation RBCanvas
- (void)wakeFrames {
  if (self.reduced || self.frames)
    return;
  __weak RBCanvas *weak = self;
  self.frames = [NSTimer timerWithTimeInterval:1. / 60
                                       repeats:YES
                                         block:^(NSTimer *timer) {
                                           RBCanvas *bar = weak;
                                           double t = now();
                                           bar.needsDisplay = YES;
                                           if ((t - bar.changed) * bar.speed >= .32)
                                             bar.outgoing = nil;
                                           if (!bar || bar.reduced || !bar.active ||
                                               (!bar.outgoing && (t - bar.lastPress) * bar.speed >= .48)) {
                                             [timer invalidate];
                                             bar.frames = nil;
                                           }
                                         }];
  [NSRunLoop.mainRunLoop addTimer:self.frames forMode:NSRunLoopCommonModes];
}
- (void)touchAt:(CGFloat)x {
  if (!self.active || self.reduced)
    return;
  self.downX = MAX(0, MIN(NSWidth(self.bounds), x));
  self.lastPress = now();
  self.needsDisplay = YES;
  [self wakeFrames];
}
- (NSImage *)snapshot {
  return [self frameWithMotion:NO];
}
- (NSImage *)frameWithMotion:(BOOL)animation {
  NSSize s = self.bounds.size;
  NSBitmapImageRep *rep = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL
                                                                  pixelsWide:s.width * 2
                                                                  pixelsHigh:s.height * 2
                                                               bitsPerSample:8
                                                             samplesPerPixel:4
                                                                    hasAlpha:YES
                                                                    isPlanar:NO
                                                              colorSpaceName:NSDeviceRGBColorSpace
                                                                 bytesPerRow:0
                                                                bitsPerPixel:0];
  rep.size = s;
  [NSGraphicsContext saveGraphicsState];
  NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
  if (animation)
    [self drawRect:self.bounds];
  else
    [self paintScene];
  [NSGraphicsContext restoreGraphicsState];
  NSImage *im = [[NSImage alloc] initWithSize:s];
  [im addRepresentation:rep];
  return im;
}
- (void)prepare:(NSDictionary *)cfg name:(NSString *)name reduced:(BOOL)reduce {
  NSDictionary *next = cfg[@"smart"];
  BOOL enable = [next[@"canvas"] boolValue];
  BOOL change = ![name isEqual:self.sceneName];
  if (change || reduce || !enable)
    self.outgoing = nil;
  if (change && self.active && enable && !reduce && self.subviews.count && ![name isEqual:@"tool.Clean"] &&
      ![cfg[@"motion"] isEqual:@"None"]) {
    self.outgoing = [self snapshot];
    self.origin = now() - self.lastPress < .55 ? self.downX : NSMidX(self.bounds);
    self.changed = now();
  }
  self.sceneName = name;
  self.style = next;
  self.reduced = reduce;
  self.active = enable;
  self.transition = ([name hasPrefix:@"page.Home.0.."] && [cfg[@"motion"] isEqual:@"Ripple"] &&
                     now() - self.lastPress > .55)
                        ? @"Fade"
                        : cfg[@"motion"];
  self.speed = MAX(.4, [cfg[@"speed"] doubleValue]);
  if (self.outgoing)
    [self wakeFrames];
  if (reduce || !enable) {
    [self.frames invalidate];
    self.frames = nil;
    self.lastPress = 0;
  }
  self.needsDisplay = YES;
}
- (NSColor *)accent {
  return rgb(self.style[@"canvasAccent"]);
}
- (void)light:(double)x width:(double)w color:(NSColor *)c intensity:(double)a {
  if (a <= 0)
    return;
  NSGradient *g = [[NSGradient alloc] initWithStartingColor:[c colorWithAlphaComponent:a]
                                                endingColor:[c colorWithAlphaComponent:0]];
  [g drawInRect:NSMakeRect(x - w * .5, -12, w, 54) relativeCenterPosition:NSZeroPoint];
}
- (void)meter:(Tile *)key width:(double)w color:(NSColor *)ink {
  double span = MIN(w - ([self.style[@"canvasPercent"] boolValue] && w >= 175 ? 42 : 14),
                    [self.style[@"canvasSpan"] doubleValue]),
         left = (w - span) / 2, v = MAX(0, key.reading), length = span - 31;
  NSString *mode = self.style[@"canvasMeter"];
  if ([mode isEqual:@"Line"]) {
    [[ink colorWithAlphaComponent:.2] setFill];
    [pill(left + 30, 13.5, length, 3) fill];
    [ink setFill];
    if (v > 0)
      [pill(left + 30, 13.5, length * v, 3) fill];
    disc(left + 30 + length * v, 15, 3.3, ink);
  } else {
    int n = MAX(6, floor(length / 4.5));
    for (int i = 0; i < n; i++) {
      double h = [mode isEqual:@"Dots"] ? 2.5 : 3 + 10. * i / (n - 1);
      [[ink colorWithAlphaComponent:(i + .5 <= v * n ? 1 : .22)] setFill];
      [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(left + 30 + i * length / n, 15 - h / 2, 2.4, h)
                                       xRadius:1.2
                                       yRadius:1.2] fill];
    }
  }
  if ([self.style[@"canvasPercent"] boolValue] && w >= 175) {
    NSString *value = [NSString stringWithFormat:@"%.0f", v * 100];
    [value drawAtPoint:NSMakePoint(left + span + 1, 8)
        withAttributes:@{
          NSFontAttributeName : [NSFont monospacedDigitSystemFontOfSize:10 weight:NSFontWeightMedium],
          NSForegroundColorAttributeName : ink
        }];
  }
}
- (void)label:(NSString *)title
         icon:(NSImage *)icon
         font:(NSFont *)font
        color:(NSColor *)ink
        width:(double)w
        right:(BOOL)right {
  if (w < 6)
    return;
  CGFloat side = MIN([self.style[@"canvasIcon"] doubleValue], w - 4);
  if (icon && title.length)
    side = MIN(side, 14);
  if (icon && icon.template) {
    NSImageSymbolConfiguration *sym =
        [[NSImageSymbolConfiguration configurationWithPointSize:side weight:NSFontWeightMedium]
            configurationByApplyingConfiguration:[NSImageSymbolConfiguration
                                                     configurationWithPaletteColors:@[ ink ]]];
    icon = [icon imageWithSymbolConfiguration:sym] ?: icon;
  }
  NSMutableParagraphStyle *ps = [NSMutableParagraphStyle new];
  ps.lineBreakMode = NSLineBreakByTruncatingTail;
  NSDictionary *attrs =
      @{NSFontAttributeName : font, NSForegroundColorAttributeName : ink, NSParagraphStyleAttributeName : ps};
  NSSize size = [title sizeWithAttributes:attrs];
  double gap = icon && title.length ? 6 : 0;
  if (icon && w < side + gap + 19) {
    title = @"";
    size.width = 0;
    gap = 0;
  }
  double textW = MIN(ceil(size.width) + .5, MAX(0, w - 6 - (icon ? side : 0) - gap));
  if (!title.length)
    textW = 0;
  double x = round((w - textW - (icon ? side : 0) - gap) / 2);
  if (icon) {
    NSSize sz = icon.size;
    double scale = side / MAX(1, MAX(sz.width, sz.height));
    double cx = x + side / 2 + (right ? textW + gap : 0);
    [icon drawInRect:NSMakeRect(cx - sz.width * scale / 2, 15 - sz.height * scale / 2, sz.width * scale,
                                sz.height * scale)
            fromRect:NSZeroRect
           operation:NSCompositingOperationSourceOver
            fraction:1];
    if (!right)
      x += side + gap;
  }
  if (title.length)
    [title drawInRect:NSMakeRect(x, round((30 - size.height) / 2), textW, ceil(size.height) + 1)
        withAttributes:attrs];
}
- (void)key:(Tile *)b width:(double)w {
  NSDictionary *s = self.style;
  NSColor *ink = b.contentTintColor ?: NSColor.whiteColor;
  if (b.meter)
    ink = rgb(s[b.meter == 1 ? @"canvasSun" : @"canvasSound"]);
  if (b.recommendation && b.modelPick)
    ink = self.accent;
  if ([b.uid isEqual:@"m1"] && b.halo)
    ink = self.accent;
  if ([s[@"canvasMono"] boolValue])
    ink = self.accent;
  if ([s[@"canvasBare"] boolValue] && !b.effect && !b.explicitPanel && ![s[@"canvasMono"] boolValue])
    ink = [ink blendedColorWithFraction:b.meter ? .20 : .13 ofColor:NSColor.whiteColor] ?: ink;
  if (b.customInk)
    ink = b.customInk;
  if (b.reason)
    ink = [ink colorWithAlphaComponent:.45];
  BOOL home = [self.sceneName hasPrefix:@"page.Home."];
  BOOL featured = b.recommendation || ([b.uid isEqual:@"m1"] && home);
  NSBezierPath *path = [NSBezierPath bezierPathWithRoundedRect:NSInsetRect(b.bounds, 1, 1)
                                                       xRadius:b.layer.cornerRadius
                                                       yRadius:b.layer.cornerRadius];
  if (b.panel && !b.recommendation && (b.explicitPanel || ![s[@"canvasBare"] boolValue] || b.effect)) {
    [b.panel setFill];
    [path fill];
  }
  if (featured && ![s[@"canvasBare"] boolValue]) {
    double a = [s[@"canvasFill"] doubleValue];
    if (a > 0)
      wash(path, @[ [ink colorWithAlphaComponent:a * .42], [ink colorWithAlphaComponent:a] ], 90);
  }
  if (b.outline)
    stroke(path, b.outline, 1);
  if (b.highlighted) {
    [[ink colorWithAlphaComponent:.24] setFill];
    [path fill];
  }
  if (b.effect) {
    [b paintEffect];
    return;
  }
  if (b.meter && w >= 96 && b.reading >= 0) {
    double span = MIN(w - ([self.style[@"canvasPercent"] boolValue] && w >= 175 ? 42 : 14),
                      [self.style[@"canvasSpan"] doubleValue]);
    [self meter:b width:w color:ink];
    NSAffineTransform *p = [NSAffineTransform transform];
    [p translateXBy:(w - span) / 2 yBy:0];
    [p concat];
    [self label:@"" icon:b.image font:b.font color:ink width:21 right:NO];
    return;
  }
  NSString *title = b.image && b.imagePosition == NSImageOnly
                        ? @""
                        : [b.title stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet];
  NSImage *icon = b.imagePosition == NSNoImage ? nil : b.image;
  if (b.recommendation) {
    NSString *mode = s[@"canvasLabels"];
    if ([mode isEqual:@"Icons"])
      title = @"";
    if ([mode isEqual:@"Text"]) {
      icon = nil;
      title = b.recommendation;
    }
  }
  [self label:title ?: @"" icon:icon font:b.font color:ink width:w right:b.imagePosition == NSImageRight];
}
- (void)pad:(RBPad *)p width:(double)w {
  NSColor *ink = [self.style[@"canvasMono"] boolValue] ? self.accent : p.color;
  NSRect rect = NSInsetRect(p.bounds, 2, 1);
  NSBezierPath *shape = [NSBezierPath bezierPathWithRoundedRect:rect
                                                        xRadius:[self.style[@"canvasPadRadius"] doubleValue]
                                                        yRadius:[self.style[@"canvasPadRadius"] doubleValue]];
  [[ink colorWithAlphaComponent:p.tracking ? .18
                                : [self.style[@"canvasBare"] boolValue]
                                    ? 0
                                    : [self.style[@"canvasToolFill"] doubleValue]] setFill];
  [shape fill];
  [shape addClip];
  if (p.picture)
    [p.picture drawInRect:rect];
  if (p.marker >= 0) {
    [ink setFill];
    [pill(3 + p.marker * (w - 8), 4, 2, 22) fill];
  }
  [self label:p.caption ?: @""
         icon:nil
         font:[NSFont systemFontOfSize:[self.style[@"canvasToolSize"] doubleValue] weight:NSFontWeightMedium]
        color:ink
        width:w - 2
        right:NO];
}
- (void)paintScene {
  [NSColor.blackColor setFill];
  NSRectFill(self.bounds);
  for (NSView *v in self.subviews) {
    if (v.hidden)
      continue;
    [NSGraphicsContext saveGraphicsState];
    NSRectClip(v.frame);
    NSAffineTransform *p = [NSAffineTransform transform];
    [p translateXBy:NSMinX(v.frame) yBy:NSMinY(v.frame)];
    [p concat];
    // Transform only the paint. The physical hit area stays fixed during spring feedback.
    double age = (now() - self.lastPress) * self.speed;
    if (!self.reduced && age >= 0 && age < .48 && [v isKindOfClass:Tile.class] &&
        self.downX >= NSMinX(v.frame) && self.downX < NSMaxX(v.frame)) {
      double scale = 1 - [self.style[@"canvasSpring"] doubleValue] * exp(-age * 9) * sin(age * 22) * 1.8;
      NSAffineTransform *press = [NSAffineTransform transform];
      [press translateXBy:NSMidX(v.bounds) yBy:15];
      [press scaleBy:scale];
      [press translateXBy:-NSMidX(v.bounds) yBy:-15];
      [press concat];
    }
    if ([v isKindOfClass:RBControlRail.class]) {
      Rail *cell = (Rail *)[(NSSlider *)v cell];
      NSRect track = NSInsetRect(v.bounds, 9, 0);
      [cell drawBarInside:track flipped:NO];
      [cell drawKnob:[cell knobRectFlipped:NO]];
    }
    if ([v isKindOfClass:RBRailIcon.class]) {
      NSImageView *icon = (NSImageView *)v;
      [self label:@""
             icon:icon.image
             font:[NSFont systemFontOfSize:12]
            color:icon.contentTintColor
            width:NSWidth(v.bounds)
            right:NO];
    }
    if ([v isKindOfClass:Tile.class])
      [self key:(Tile *)v width:NSWidth(v.frame)];
    if ([v isKindOfClass:RBPad.class])
      [self pad:(RBPad *)v width:NSWidth(v.frame)];
    [NSGraphicsContext restoreGraphicsState];
  }
}
- (void)drawRect:(NSRect)dirty {
  if (!self.active) {
    [super drawRect:dirty];
    return;
  }
  double t = now(), u = MIN(1, (t - self.changed) * self.speed / .32), ease = 1 - pow(1 - u, 3),
         width = NSWidth(self.bounds);
  [self paintScene];
  if (self.outgoing && u < 1) {
    if ([self.transition isEqual:@"Ripple"]) {
      double r = MAX(self.origin, width - self.origin) * ease;
      [NSGraphicsContext saveGraphicsState];
      NSBezierPath *clip = [NSBezierPath bezierPathWithRect:self.bounds];
      [clip appendBezierPathWithRect:NSMakeRect(self.origin - r, 0, 2 * r, 30)];
      clip.windingRule = NSWindingRuleEvenOdd;
      [clip addClip];
      [self.outgoing drawInRect:self.bounds];
      [NSGraphicsContext restoreGraphicsState];
      for (int sign = -1; sign <= 1; sign += 2)
        [self light:self.origin + sign * r width:70 color:self.accent intensity:.30 * (1 - u)];
    } else {
      double dx = [self.transition isEqual:@"Slide"] ? (self.origin < width / 2 ? 1 : -1) * ease * width : 0;
      [self.outgoing drawInRect:NSOffsetRect(self.bounds, dx, 0)
                       fromRect:NSZeroRect
                      operation:NSCompositingOperationSourceOver
                       fraction:1 - ease];
    }
  }
  double age = (t - self.lastPress) * self.speed / .48;
  if (!self.reduced && age < 1) {
    double intensity = [self.style[@"canvasGlow"] doubleValue] * pow(1 - age, 2);
    [self light:self.downX width:85 + 175 * (1 - pow(1 - age, 3)) color:self.accent intensity:intensity];
    if ([self.style[@"canvasWave"] boolValue])
      for (int i = -1; i <= 1; i += 2)
        [self light:self.downX + i * 330 * (1 - pow(1 - age, 2))
                width:60
                color:self.accent
            intensity:intensity * .48];
  }
}
@end
