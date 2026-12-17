@interface LevelSlider : NSSlider
@property NSDictionary *prefs;
@property double prior, anchor, previousX, lastTap, lastTime, velocity;
@property BOOL dragging, locked;
@property int revision;
@property CGFloat trailX;
@end
@implementation LevelSlider
- (void)commit:(double)value {
  self.doubleValue = MIN(self.maxValue, MAX(self.minValue, value));
  [self sendAction:self.action to:self.target];
}
- (void)beginAt:(NSPoint)p {
  self.revision++;
  self.dragging = YES;
  self.locked = NO;
  self.prior = self.doubleValue;
  self.anchor = self.previousX = p.x;
  self.lastTime = now();
  self.velocity = 0;
}
- (void)moveTo:(NSPoint)p {
  if (!self.dragging || self.locked)
    return;
  double w = MAX(10, self.bounds.size.width), t = now(), dx = (p.x - self.previousX) / w;
  self.velocity = dx / MAX(.01, t - self.lastTime);
  double value = self.minValue + (self.maxValue - self.minValue) * p.x / w;
  if ([self.prefs[@"fine"] boolValue] && (p.y < 6 || p.y > self.bounds.size.height - 6))
    value = self.doubleValue + dx * .17;
  self.lastTime = t;
  self.previousX = p.x;
  [self commit:value];
}
- (void)coast:(double)v token:(int)token {
  if (token != self.revision || fabs(v) < .015 || !self.superview)
    return;
  [self commit:self.doubleValue + v * .025];
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 25 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
    [self coast:v * .78 token:token];
  });
}
- (void)endAt:(NSPoint)p cancel:(BOOL)cancel {
  if (!self.dragging)
    return;
  self.dragging = NO;
  if (self.locked)
    return;
  if (cancel || ([self.prefs[@"cancel"] boolValue] && !NSPointInRect(p, NSInsetRect(self.bounds, -2, -2)))) {
    [self commit:self.prior];
    return;
  }
  if (fabs(p.x - self.anchor) < 5) {
    BOOL twice = now() - self.lastTap < NSEvent.doubleClickInterval;
    self.lastTap = now();
    if (twice && [self.prefs[@"doubleReset"] boolValue])
      [self commit:[self.prefs[self.tag == 101 ? @"brightness" : @"volume"] doubleValue] / 100];
    else if ([self.prefs[@"step"] boolValue])
      [self commit:self.prior + ((p.x / self.bounds.size.width > self.prior) ? .01 : -.01)];
    else
      [self moveTap:p];
  } else if ([self.prefs[@"coast"] boolValue] && now() - self.lastTime < .1)
    [self coast:MAX(-.6, MIN(.6, self.velocity)) token:self.revision];
  if ([self.prefs[@"cues"] boolValue])
    tone(self.tag == 101 ? 12 : 0);
  if ([self.prefs[@"trail"] boolValue] && ![self.prefs[@"reduce"] boolValue]) {
    CALayer *line = [CALayer layer];
    CGFloat w = self.bounds.size.width;
    line.frame = CGRectMake(MIN(self.prior, self.doubleValue) * w, 2,
                            MAX(2, fabs(self.doubleValue - self.prior) * w), 2);
    line.backgroundColor = NSColor.whiteColor.CGColor;
    self.wantsLayer = YES;
    [self.layer addSublayer:line];
    line.opacity = 0;
    CABasicAnimation *a = [CABasicAnimation animationWithKeyPath:@"opacity"];
    a.fromValue = @1;
    a.toValue = @0;
    a.duration = .55;
    [line addAnimation:a forKey:@"trace"];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC), dispatch_get_main_queue(), ^{
      [line removeFromSuperlayer];
    });
  }
}
- (void)moveTap:(NSPoint)p {
  [self commit:self.minValue + (self.maxValue - self.minValue) * p.x / self.bounds.size.width];
}
- (void)touchesBeganWithEvent:(NSEvent *)e {
  NSSet *touches = [e touchesMatchingPhase:NSTouchPhaseTouching inView:self];
  if (touches.count > 1 && [self.prefs[@"lock"] boolValue]) {
    self.locked = YES;
    return;
  }
  if (!self.dragging)
    [self beginAt:[touches.anyObject locationInView:self]];
}
- (void)touchesMovedWithEvent:(NSEvent *)e {
  NSTouch *t = [e touchesMatchingPhase:NSTouchPhaseMoved inView:self].anyObject;
  if (t)
    [self moveTo:[t locationInView:self]];
}
- (void)touchesEndedWithEvent:(NSEvent *)e {
  NSTouch *t = [e touchesMatchingPhase:NSTouchPhaseEnded inView:self].anyObject;
  if (t)
    [self endAt:[t locationInView:self] cancel:NO];
}
- (void)touchesCancelledWithEvent:(NSEvent *)e {
  [self endAt:NSZeroPoint cancel:YES];
}
@end
