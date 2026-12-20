// Vector marks use a 24-point square with the origin at its center.
static void rbLine(double x, double y, double X, double Y, double size, NSColor *ink) {
  NSBezierPath *path = [NSBezierPath bezierPath];
  path.lineCapStyle = NSLineCapStyleRound;
  [path moveToPoint:NSMakePoint(x, y)];
  [path lineToPoint:NSMakePoint(X, Y)];
  stroke(path, ink, size);
}
static void rbArc(double x, double y, double radius, double a, double b, double size, NSColor *ink) {
  NSBezierPath *path = [NSBezierPath bezierPath];
  path.lineCapStyle = NSLineCapStyleRound;
  [path appendBezierPathWithArcWithCenter:NSMakePoint(x, y) radius:radius startAngle:a endAngle:b];
  stroke(path, ink, size);
}
static void rbMark(NSString *uid, double cx, double size, double value, double response, NSColor *ink) {
  [NSGraphicsContext saveGraphicsState];
  NSAffineTransform *xf = [NSAffineTransform transform];
  [xf translateXBy:cx yBy:15];
  [xf scaleBy:size / 24];
  [xf concat];
  NSColor *white = [ink blendedColorWithFraction:.7 ofColor:NSColor.whiteColor] ?: ink;
  if ([uid isEqual:@"brightness"]) {
    disc(0, 0, 4.6, ink);
    disc(-1, 1, 2.4, white);
    for (int j = 0; j < 8; j++) {
      double a = M_PI * j / 4 + value * .32 + response * .45;
      rbLine(7 * cos(a), 7 * sin(a), 10 * cos(a), 10 * sin(a), 1.9, ink);
    }
  } else if ([uid isEqual:@"volume"]) {
    NSBezierPath *body = [NSBezierPath bezierPath];
    [body moveToPoint:NSMakePoint(-9, -3)];
    [body lineToPoint:NSMakePoint(-6, -3)];
    [body lineToPoint:NSMakePoint(-1, -7)];
    [body lineToPoint:NSMakePoint(-1, 7)];
    [body lineToPoint:NSMakePoint(-6, 3)];
    [body lineToPoint:NSMakePoint(-9, 3)];
    [body closePath];
    body.lineJoinStyle = NSLineJoinStyleRound;
    stroke(body, white, 1.3);
    [white setFill];
    [body fill];
    for (int j = 0; j < 3; j++)
      rbArc(-2, 0, 5 + j * 3.5 + response, -40, 40, 1.9,
            [ink colorWithAlphaComponent:value > j * .33 ? 1 : .22]);
  } else if ([uid isEqual:@"m1"]) {
    NSBezierPath *tri = [NSBezierPath bezierPath];
    tri.lineJoinStyle = NSLineJoinStyleRound;
    [tri moveToPoint:NSMakePoint(-9, -6)];
    [tri lineToPoint:NSMakePoint(0, 0)];
    [tri lineToPoint:NSMakePoint(-9, 6)];
    [tri closePath];
    stroke(tri, white, 2.3);
    [white setFill];
    [tri fill];
    for (int i = 0; i < 2; i++)
      rbLine(5 + i * 4, -5 - response * 2, 5 + i * 4, 5 + response * 2, 2.6, ink);
  } else if ([uid isEqual:@"hub"]) {
    for (int j = 0; j < 4; j++) {
      double x = (j % 2 ? 1 : -1) * (5 + response), y = (j < 2 ? 1 : -1) * (5 + response);
      if (j == 1)
        disc(x, y, 3.8, ink);
      else
        stroke([NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x - 3, y - 3, 6, 6)
                                               xRadius:1.75
                                               yRadius:1.75],
               white, 1.8);
    }
  }
  [NSGraphicsContext restoreGraphicsState];
}
