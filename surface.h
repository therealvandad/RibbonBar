// A direct-touch surface for transient tools. Coordinates are normalized and clamped.
typedef void (^RBMove)(double, NSInteger);
@interface RBPad : NSView
@property(copy) RBMove move;
@property id finger;
@property NSImage *picture;
@property NSString *caption;
@property NSColor *color;
@property double marker;
@property BOOL tracking, tapAction;
@end
@implementation RBPad
- (void)setNeedsDisplay:(BOOL)dirty {
  [super setNeedsDisplay:dirty];
  if (dirty && painted(self))
    self.superview.needsDisplay = YES;
}
- (instancetype)initWithFrame:(NSRect)f {
  if ((self = [super initWithFrame:f])) {
    self.allowedTouchTypes = NSTouchTypeMaskDirect;
    self.marker = -1;
    self.color = rgb(@"91E4CA");
    self.wantsLayer = YES;
  }
  return self;
}
- (void)drawRect:(NSRect)rect {
  if (painted(self))
    return;
  NSRect r = NSInsetRect(self.bounds, 2, 1);
  [[self.color colorWithAlphaComponent:.115] setFill];
  [[NSBezierPath bezierPathWithRoundedRect:r xRadius:8 yRadius:8] fill];
  if (self.picture)
    [self.picture drawInRect:r];
  if (self.marker >= 0) {
    [self.color setFill];
    NSRectFill(NSMakeRect(3 + self.marker * (r.size.width - 4), 4, 2, 22));
  }
  if (self.caption.length) {
    NSDictionary *attrs = @{
      NSFontAttributeName : [NSFont systemFontOfSize:12 weight:NSFontWeightMedium],
      NSForegroundColorAttributeName : self.color
    };
    NSSize size = [self.caption sizeWithAttributes:attrs];
    [self.caption drawAtPoint:NSMakePoint(floor((self.bounds.size.width - size.width) / 2),
                                          floor((30 - size.height) / 2))
               withAttributes:attrs];
  }
}
- (void)point:(NSPoint)p phase:(NSInteger)phase {
  double x = MAX(0, MIN(1, p.x / MAX(1, self.bounds.size.width)));
  if (phase == 0)
    self.tracking = YES;
  if (!self.tracking)
    return;
  if (phase >= 2)
    self.tracking = NO;
  if (phase != 3)
    [canvasOf(self.superview) touchAt:NSMinX(self.frame) + p.x];
  if (self.move)
    self.move(x, phase);
  self.needsDisplay = YES;
}
- (BOOL)accessibilityPerformPress {
  if (!self.tapAction || !self.move || self.tracking || !self.superview)
    return NO;
  NSPoint center = NSMakePoint(NSMidX(self.bounds), NSMidY(self.bounds));
  [self point:center phase:0];
  [self point:center phase:2];
  return YES;
}
- (void)event:(NSEvent *)e phase:(NSInteger)phase {
  for (NSTouch *t in [e touchesMatchingPhase:phase == 0   ? NSTouchPhaseBegan
                                             : phase == 1 ? NSTouchPhaseMoved
                                             : phase == 2 ? NSTouchPhaseEnded
                                                          : NSTouchPhaseCancelled
                                      inView:self]) {
    if (!phase && !self.finger)
      self.finger = t.identity;
    if (![t.identity isEqual:self.finger])
      continue;
    if (phase >= 2)
      self.finger = nil;
    [self point:[t locationInView:self] phase:phase];
    break;
  }
}
- (void)touchesBeganWithEvent:(NSEvent *)e {
  [self event:e phase:0];
}
- (void)touchesMovedWithEvent:(NSEvent *)e {
  [self event:e phase:1];
}
- (void)touchesEndedWithEvent:(NSEvent *)e {
  [self event:e phase:2];
}
- (void)touchesCancelledWithEvent:(NSEvent *)e {
  self.finger = nil;
  [self point:NSZeroPoint phase:3];
}
- (void)mouseDown:(NSEvent *)e {
  [self point:[self convertPoint:e.locationInWindow fromView:nil] phase:0];
}
- (void)mouseDragged:(NSEvent *)e {
  [self point:[self convertPoint:e.locationInWindow fromView:nil] phase:1];
}
- (void)mouseUp:(NSEvent *)e {
  [self point:[self convertPoint:e.locationInWindow fromView:nil] phase:2];
}
@end
static NSInteger rbIndex(double x, NSInteger count) {
  return MAX(0, MIN(count - 1, (NSInteger)floor(x * count)));
}
static NSImage *inlineImage(NSString *str) {
  if (![str isKindOfClass:NSString.class] || ![str hasPrefix:@"data:image/png;base64,"] ||
      str.length > 600000)
    return nil;
  return [[NSImage alloc] initWithData:[[NSData alloc] initWithBase64EncodedString:[str substringFromIndex:22]
                                                                           options:0]];
}
static NSString *keyHint(NSString *combo) {
  NSString *tail = [combo substringFromIndex:combo.length - 1];
  for (NSString *word in @[
         @"space", @"return", @"tab", @"left", @"right", @"down", @"up", @"esc", @"delete", @"home", @"end",
         @"pageup", @"pagedown", @"F10", @"F11", @"F12", @"F9", @"F5"
       ])
    if ([combo hasSuffix:word])
      tail = word;
  NSString *mods = [combo substringToIndex:combo.length - tail.length];
  return [NSString stringWithFormat:@"%@%@%@%@%@", [mods containsString:@"x"] ? @"⌃" : @"",
                                    [mods containsString:@"o"] ? @"⌥" : @"",
                                    [mods containsString:@"s"] ? @"⇧" : @"",
                                    [mods containsString:@"c"] ? @"⌘" : @"", tail.uppercaseString];
}
static NSArray *letters(void) {
  return @[
    @"A", @"B", @"C", @"D", @"E", @"F", @"G", @"H", @"I", @"J", @"K", @"L", @"M",
    @"N", @"O", @"P", @"Q", @"R", @"S", @"T", @"U", @"V", @"W", @"X", @"Y", @"Z"
  ];
}
static NSString *shortLabel(NSString *s, NSUInteger limit) {
  if (s.length <= limit)
    return s;
  return [[s substringWithRange:[s rangeOfComposedCharacterSequencesForRange:NSMakeRange(0, limit - 1)]]
      stringByAppendingString:@"…"];
}
