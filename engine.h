#import <QuartzCore/QuartzCore.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#import <WebKit/WebKit.h>
#import <mach/mach.h>
static NSString *root(void) {
  return [NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/RibbonBar"];
}
static NSString *path(NSString *s) { return [root() stringByAppendingPathComponent:s]; }
static NSString *resource(NSString *name) {
  return [NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:name];
}
static NSDictionary *load(NSString *s) {
  NSData *d =
      [NSData dataWithContentsOfFile:[@[ @"default.json", @"optional.json" ] containsObject:s] ? resource(s)
                                                                                               : path(s)];
  return d ? [NSJSONSerialization JSONObjectWithData:d options:0 error:nil] : nil;
}
static NSColor *rgb(NSString *s) {
  long n = strtol(s.UTF8String, NULL, 16);
  return [NSColor colorWithSRGBRed:(n >> 16 & 255) / 255.
                             green:(n >> 8 & 255) / 255.
                              blue:(n & 255) / 255.
                             alpha:1];
}
static double now(void) { return NSProcessInfo.processInfo.systemUptime; }
static NSString *duration(double t) {
  int n = MAX(0, (int)t);
  return [NSString stringWithFormat:@"%02d:%02d", n / 60, n % 60];
}
#import "art.h"
#import "extras.h"
#import "canvas-api.h"
#import "surface.h"
#import "desktop.h"
#import "signals.h"
#import "context.h"
#import "typing.h"
@interface Tile : NSButton
@property NSColor *panel, *outline, *customInk;
@property BOOL modelPick, explicitPanel;
- (void)paintEffect;
@property NSString *recommendation;
@property pid_t appPID;
@property NSString *uid, *reason, *original;
@property NSCellImagePosition priorPosition;
@property BOOL roll;
@property(copy) RBMove track;
@property id finger;
@property NSColor *ink;
@property NSString *effect;
@property NSMutableArray *history;
@property double phase;
@property NSColor *halo;
@property NSInteger meter;
@property float reading;
@property BOOL animateTouch;
@end
@implementation Tile
- (void)setNeedsDisplay:(BOOL)dirty {
  [super setNeedsDisplay:dirty];
  if (dirty && painted(self))
    self.superview.needsDisplay = YES;
}
- (void)direct:(NSEvent *)e phase:(NSInteger)phase {
  for (NSTouch *t in [e touchesMatchingPhase:phase == 0   ? NSTouchPhaseBegan
                                             : phase == 1 ? NSTouchPhaseMoved
                                                          : NSTouchPhaseEnded
                                      inView:self]) {
    if (!phase && !self.finger)
      self.finger = t.identity;
    if (![self.finger isEqual:t.identity])
      continue;
    if (phase == 2)
      self.finger = nil;
    [canvasOf(self.superview) touchAt:[t locationInView:self.superview].x];
    self.track(MAX(0, MIN(1, [t locationInView:self.superview].x / 994)), phase);
    break;
  }
}
- (void)touchesBeganWithEvent:(NSEvent *)e {
  if (self.track)
    [self direct:e phase:0];
  else
    [super touchesBeganWithEvent:e];
}
- (void)touchesMovedWithEvent:(NSEvent *)e {
  if (self.track)
    [self direct:e phase:1];
  else
    [super touchesMovedWithEvent:e];
}
- (void)touchesEndedWithEvent:(NSEvent *)e {
  if (self.track)
    [self direct:e phase:2];
  else
    [super touchesEndedWithEvent:e];
}
- (void)touchesCancelledWithEvent:(NSEvent *)e {
  if (NSWidth(self.bounds) < 90 && canvasOf(self.superview).miss)
    canvasOf(self.superview).miss();
  if (self.track) {
    self.finger = nil;
    self.track(0, 3);
  } else
    [super touchesCancelledWithEvent:e];
}
- (void)setTitle:(NSString *)t {
  NSString *old = self.title;
  [super setTitle:t];
  if (painted(self)) {
    if (![old isEqual:t])
      self.superview.needsDisplay = YES;
    return;
  }
  if (!self.roll || !self.superview || old.length != t.length || self.image || [old isEqual:t])
    return;
  NSDictionary *attrs = @{NSFontAttributeName : self.font};
  CGFloat left = (self.bounds.size.width - [t sizeWithAttributes:attrs].width) / 2;
  for (NSUInteger i = 0; i < t.length; i++) {
    unichar c = [t characterAtIndex:i];
    if (c < '0' || c > '9' || [old characterAtIndex:i] == c)
      continue;
    CATextLayer *digit = [CATextLayer layer];
    digit.string = [t substringWithRange:NSMakeRange(i, 1)];
    digit.fontSize = self.font.pointSize;
    digit.contentsScale = 2;
    digit.frame = CGRectMake(left + [[t substringToIndex:i] sizeWithAttributes:attrs].width, 6, 9, 18);
    digit.backgroundColor = self.layer.backgroundColor;
    digit.foregroundColor = self.contentTintColor.CGColor;
    [self.layer addSublayer:digit];
    CABasicAnimation *roll = [CABasicAnimation animationWithKeyPath:@"transform.translation.y"];
    roll.fromValue = @8;
    roll.toValue = @0;
    roll.duration = .15;
    [digit addAnimation:roll forKey:@"digit"];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 150 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
      [digit removeFromSuperlayer];
    });
  }
}
- (void)highlight:(BOOL)pressed {
  [super highlight:pressed];
  if (painted(self)) {
    self.superview.needsDisplay = YES;
    if (pressed && !self.track)
      [canvasOf(self.superview) touchAt:NSMidX(self.frame)];
    return;
  }
  if (!self.animateTouch)
    return;
  CABasicAnimation *press = [CABasicAnimation animationWithKeyPath:@"transform.scale"];
  press.fromValue = @([self.layer.presentationLayer valueForKeyPath:@"transform.scale"]
                          ? [[self.layer.presentationLayer valueForKeyPath:@"transform.scale"] doubleValue]
                          : 1);
  press.toValue = pressed ? @.87 : @1;
  press.duration = pressed ? .085 : .21;
  press.timingFunction = [CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseOut];
  press.removedOnCompletion = !pressed;
  press.fillMode = kCAFillModeForwards;
  [self.layer addAnimation:press forKey:@"pressure"];
}
- (void)drawRect:(NSRect)dirty {
  if (painted(self))
    return;
  if (self.halo) {
    NSGradient *light = [[NSGradient alloc]
        initWithStartingColor:[self.halo colorWithAlphaComponent:self.highlighted ? .48 : .19]
                  endingColor:[self.halo colorWithAlphaComponent:0]];
    [light drawInRect:NSMakeRect(NSMidX(self.bounds) - 43, -4, 86, 38) relativeCenterPosition:NSZeroPoint];
  }
  if (self.image && (self.imagePosition == NSImageLeft || self.imagePosition == NSImageRight)) {
    CGFloat needed = ceil(self.cell.cellSize.width) + 3;
    NSRect content = NSInsetRect(self.bounds, MAX(3, floor((self.bounds.size.width - needed) / 2)), 0);
    [self.cell drawWithFrame:content inView:self];
  } else
    [super drawRect:dirty];
  if (self.meter && self.reading >= 0 && NSWidth(self.bounds) >= 132) {
    for (int i = 0; i < 16; ++i) {
      CGFloat x = NSMidX(self.bounds) + (i < 8 ? -58 + i * 5 : 21 + (i - 8) * 5);
      CGFloat h = 3 + 6.0 * i / 15;
      [[self.halo colorWithAlphaComponent:i < round(self.reading * 16) ? .91 : .23] setFill];
      [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x, 15 - h / 2, 2, h) xRadius:1 yRadius:1] fill];
    }
  }
  [self paintEffect];
}
- (void)paintEffect {
  if (!self.effect)
    return;
  double w = self.bounds.size.width, t = self.phase;
  [NSGraphicsContext saveGraphicsState];
  [[NSBezierPath bezierPathWithRoundedRect:self.bounds xRadius:7 yRadius:7] addClip];
  if (self.ink) {
    art(self.effect, t, w, self.ink);
  } else if ([self.effect isEqual:@"live11"]) {
    [[NSColor systemMintColor] setFill];
    int j = 0;
    for (NSNumber *x in self.history) {
      CGFloat h = MAX(1, x.doubleValue * .25);
      NSRectFill(NSMakeRect(j++ * w / 30, 1, w / 30 - 1, h));
    }
  } else if ([self.effect isEqual:@"target"]) {
    [NSColor.systemMintColor setFill];
    NSRectFill(NSMakeRect(w * .44, 4, w * .12, 22));
    [NSColor.whiteColor setFill];
    NSRectFill(NSMakeRect((w - 5) * (.5 + .49 * sin(t * 3)), 1, 5, 28));
  } else if ([self.effect isEqual:@"pet"]) {
    double x = (w - 26) * (.5 + .46 * sin(t * .9));
    [@"🐈" drawAtPoint:NSMakePoint(x, 1 + fabs(sin(t * 6)) * 3)
        withAttributes:@{NSFontAttributeName : [NSFont systemFontOfSize:20]}];
  } else
    for (int i = 0; i < w; i += 5) {
      double h = 2 + 20 * pow(.5 + .5 * sin(i * .043 + t * 3) * cos(i * .071 - t * 2), 1.5);
      [[NSColor colorWithHue:fmod(.6 + i / w * .3 + t * .04, 1) saturation:.63 brightness:1
                       alpha:.98] setFill];
      [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(i, 15 - h / 2, 3, h) xRadius:1 yRadius:1] fill];
    }
  [NSGraphicsContext restoreGraphicsState];
}
@end
#import "canvas.h"
@interface Ribbon () <WKScriptMessageHandler>
@property NSString *contextID;
@property NSDictionary *sample, *suggestedWords;
@property BOOL watchingText;
@property double nextProbe;
@property NSCache *rankCache;
@property NSMutableDictionary *usedControls, *picks;
@property NSString *pickScope;
@property NSMenuItem *liveStatus;
@property NSArray *livePair;
@property pid_t livePID, pairPID;
@property BOOL probing, ranking, ranked, livePaused;
@property double stableSince, retryAfter, clipUntil;
@property NSInteger clipCounter;
@property NSDictionary *cfg;
@property(copy) void (^onExit)(void);
@property double lockUntil;
@property WKWebView *workspace;
@property NSWindow *studio;
@property WKWebView *web;
@property NSView *row;
@property NSString *page;
@property NSInteger offset;
@property NSMutableArray<Tile *> *tiles;
@property NSMutableDictionary *values;
@property double deadline, remaining, watchStart, watchTotal, lastBeat, lastTick;
@property NSInteger octave;
@property NSInteger score, tally;
@property BOOL visible;
@property NSString *front;
@property NSMutableDictionary *runtime;
@end
#define EQ(s) [u isEqual:s]
#define C self.cfg
#define A self.cfg[@"actions"]
#define V self.values
#define PAGES self.cfg[@"pages"]
#import "recovery.h"
#import "tools.h"
#import "page-style.h"
#import "core-settings.h"
@implementation Ribbon
#import "utility.h"
#import "wake.h"
#import "smart.h"
#import "gestures.h"
#import "native-tools.h"
#import "files.h"
#import "browse.h"
#import "work.h"
#import "live.h"
#import "automatic.h"
#import "startup.h"
#import "ai-tools.h"
#import "actions.h"
#import "permissions.h"

- (BOOL)reduced {
  return (ON("quietBattery") && NSProcessInfo.processInfo.lowPowerModeEnabled) || [C[@"reduce"] boolValue] ||
         NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion;
}
- (void)flash:(NSString *)msg {
  self.status.button.title = msg;
  if (self.floating && msg.length && msg.length <= 16) {
    for (Tile *key in self.tiles) {
      if (![key.uid isEqual:@"home"] || key.bounds.size.width < 94)
        continue;
      if (!self.runtime[@"caption"])
        self.runtime[@"caption"] = key.title;
      key.title = msg;
      key.imagePosition = NSNoImage;
      if (!self.reduced) {
        CATransition *fade = [CATransition animation];
        fade.duration = .12;
        [key.layer addAnimation:fade forKey:@"notice"];
      }
      break;
    }
  }
  [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(unflash) object:nil];
  [self performSelector:@selector(unflash) withObject:nil afterDelay:2];
}
- (void)unflash {
  self.status.button.title = @"";
  if (self.runtime[@"caption"]) {
    for (Tile *key in self.tiles)
      if ([key.uid isEqual:@"home"]) {
        key.title = self.runtime[@"caption"];
        key.imagePosition = NSImageLeft;
      }
    [self.runtime removeObjectForKey:@"caption"];
  }
}
- (void)editCurrentPage {
  NSString *page = self.runtime[@"editPage"];
  if (!page)
    return;
  [self.runtime removeObjectForKey:@"editPage"];
  [self.web callAsyncJavaScript:@"selectPage(name)"
                      arguments:@{@"name" : page}
                        inFrame:nil
                 inContentWorld:WKContentWorld.pageWorld
              completionHandler:nil];
}
- (void)studioOpen {
  if (!self.studio) {
    WKWebViewConfiguration *config = [WKWebViewConfiguration new];
    [config.userContentController addScriptMessageHandler:self name:@"studio"];
    self.web = [[WKWebView alloc] initWithFrame:NSMakeRect(0, 0, 1050, 680) configuration:config];
    self.studio = [[NSWindow alloc] initWithContentRect:self.web.frame
                                              styleMask:15
                                                backing:NSBackingStoreBuffered
                                                  defer:NO];
    self.studio.releasedWhenClosed = NO;
    self.studio.title = @"RibbonBar   /   Studio";
    self.studio.contentView = self.web;
    [self.studio center];
    [self.web loadFileURL:[NSURL fileURLWithPath:resource(@"studio.html")]
        allowingReadAccessToURL:[NSURL fileURLWithPath:NSBundle.mainBundle.resourcePath]];
  }
  [NSApp activateIgnoringOtherApps:YES];
  [self.studio makeKeyAndOrderFront:nil];
}
- (void)userContentController:(WKUserContentController *)ctrl didReceiveScriptMessage:(WKScriptMessage *)m {
  if (m.webView == self.workspace) {
    [self workMessage:m];
    return;
  }
  if (!m.frameInfo.mainFrame || ![m.frameInfo.request.URL.path isEqual:resource(@"studio.html")])
    return;
  if ([m.body isKindOfClass:NSDictionary.class] && m.body[@"previewKey"]) {
    NSDictionary *req = m.body;
    RBWeak;
    [self strip:@"Confirm"
          items:@[
            [NSString stringWithFormat:@"Tap to place %@   ·   %@   #%d", req[@"previewKey"], req[@"page"],
                                       [req[@"slot"] intValue] + 1],
            @"Cancel"
          ]
        handler:^(NSInteger i, double x, NSInteger phase) {
          RBStrong;
          [s baseStrip];
          if (!i)
            [s.web callAsyncJavaScript:@"acceptDrop(token)"
                             arguments:@{@"token" : req[@"token"]}
                               inFrame:nil
                        inContentWorld:WKContentWorld.pageWorld
                     completionHandler:nil];
        }];
    return;
  }
  if ([m.body isEqual:@"positions"]) {
    [self.web callAsyncJavaScript:@"positions(name,slots)"
                        arguments:@{@"slots" : R[@"controlList"] ?: @[], @"name" : R[@"controlName"] ?: @""}
                          inFrame:nil
                   inContentWorld:WKContentWorld.pageWorld
                completionHandler:nil];
    return;
  }
  if ([m.body isEqual:@"chooseApp"]) {
    NSOpenPanel *panel = NSOpenPanel.openPanel;
    panel.directoryURL = [NSURL fileURLWithPath:@"/Applications"];
    panel.allowedContentTypes = @[ UTTypeApplicationBundle ];
    [panel beginSheetModalForWindow:self.studio
                  completionHandler:^(NSModalResponse result) {
                    if (result != NSModalResponseOK)
                      return;
                    [self.web
                        callAsyncJavaScript:@"appPicked(label,value)"
                                  arguments:@{
                                    @"label" : panel.URL.lastPathComponent.stringByDeletingPathExtension,
                                    @"value" : panel.URL.path
                                  }
                                    inFrame:nil
                             inContentWorld:WKContentWorld.pageWorld
                          completionHandler:nil];
                  }];
    return;
  }
  if ([m.body isEqual:@"load"]) {
    NSString *json = [[NSString alloc]
        initWithData:[NSJSONSerialization
                         dataWithJSONObject:@[ C, load(@"default.json"), load(@"optional.json") ]
                                    options:0
                                      error:nil]
            encoding:4];
    [self.web evaluateJavaScript:[NSString stringWithFormat:@"init(...%@)", json]
               completionHandler:^(id r, NSError *e) {
                 self.runtime[@"webReady"] = @YES;
                 [self editCurrentPage];
               }];
    return;
  }
  if (![m.body isKindOfClass:NSDictionary.class])
    return;
  NSDictionary *cfg = m.body[@"cfg"];
  if (!cfg[@"pages"][@"Home"])
    return;
  NSData *d = [NSJSONSerialization dataWithJSONObject:cfg options:0 error:nil];
  if (!R[@"recoveryMode"] && [C[@"pages"][@"Home"] isKindOfClass:NSArray.class] && ![C isEqual:cfg]) {
    NSData *previous = [NSJSONSerialization dataWithJSONObject:C options:0 error:nil];
    if (![previous writeToFile:path(@"settings.previous.json") atomically:YES]) {
      [self flash:@"Backup failed"];
      return;
    }
  }
  if (![d writeToFile:path(@"settings.json") atomically:YES]) {
    [self flash:@"Save failed"];
    return;
  }
  [self resetClipboardSignal];
  self.cfg = cfg;
  [self guardAppliedLayout];
  [self applyEnvironment];
  [self clearContext];
  [self.rankCache removeAllObjects];
  if (!ON("learnPicks"))
    [self.picks removeAllObjects];
  [self go:m.body[@"page"]];
  if (!self.visible)
    [self show];
  [self.web evaluateJavaScript:@"saved()" completionHandler:nil];
}
- (BOOL)floating {
  return [C[@"floating"] boolValue];
}
- (void)go:(NSString *)p {
  if (self.lockUntil > now())
    return;
  [R removeObjectForKey:@"workActive"];
  if (PAGES[p] && ![p isEqual:@"Home"] && ![p isEqual:R[@"currentTool"]]) {
    if (R[@"currentTool"])
      R[@"previousTool"] = R[@"currentTool"];
    R[@"currentTool"] = p;
  }
  [self endTransient];
  [R removeObjectsForKeys:@[ @"expanded", @"adjustedAt" ]];
  [self.runtime removeObjectForKey:@"allPages"];
  if (self.page && ![self.page isEqual:p] && ![self.page isEqual:@"hub"])
    self.lastPage = self.page;
  self.page = p;
  self.offset = 0;
  [self render];
}
- (void)render {
  if (R[@"privateMode"]) {
    [self privateRow];
    return;
  }
  if (!self.row || R[@"surface"] || (R[@"frozen"] && ON("freeze")))
    return;
  [self forgetAdjustment];
  NSArray *prior = self.tiles.copy;
  [self.runtime removeObjectForKey:@"caption"];
  NSMutableArray *ids = [NSMutableArray arrayWithObject:[self.page isEqual:@"Home"] ? @"hub" : @"home"];
  NSArray *list = PAGES[self.page];
  BOOL hub = [self.page isEqual:@"hub"], home = [self.page isEqual:@"Home"];
  BOOL quick = self.floating && hub && !self.runtime[@"allPages"];
  if (hub) {
    NSMutableArray *a = [NSMutableArray array];
    for (NSString *n in [[PAGES allKeys] sortedArrayUsingSelector:@selector(localizedStandardCompare:)])
      [a addObject:[@"@" stringByAppendingString:n]];
    list = a;
  }
  if (!home && !hub)
    [ids addObject:@"hub"];
  NSInteger lim = home ? 16 : [self pageSize];
  if (self.offset >= list.count)
    self.offset = 0;
  if (list.count > lim)
    [ids addObject:@"back"];
  if (list.count)
    [ids addObjectsFromArray:[list subarrayWithRange:NSMakeRange(self.offset,
                                                                 MIN(lim, list.count - self.offset))]];
  if (list.count > lim)
    [ids addObject:@"next"];
  NSString *expanded = self.floating && home ? self.runtime[@"expanded"] : nil;
  if (home && !expanded)
    [self injectLive:ids];
  if (expanded)
    ids = [@[ @"home", expanded ] mutableCopy];
  if (quick) {
    ids = [NSMutableArray arrayWithObject:@"home"];
    for (NSString *item in @[ @"@Launch", @"@Windows", @"@Capture", @"@Focus" ])
      if (A[item] && PAGES[A[item][@"value"]])
        [ids addObject:item];
    [ids addObject:@"next"];
  }
  if (!quick && !(self.floating && home) && ![ids containsObject:@"edit"])
    [ids addObject:@"edit"];
  RBCanvas *canvas = canvasOf(self.row);
  NSString *pairName =
      [ids containsObject:@"live.left"] ? [self.livePair componentsJoinedByString:@"/"] : @"";
  if ([self.livePair.firstObject hasPrefix:@"word/"])
    pairName = @"writing";
  [canvas prepare:C
             name:[NSString stringWithFormat:@"page.%@.%ld.%@.%d.%@", self.page, (long)self.offset,
                                             expanded ?: @"", quick, pairName]
          reduced:self.reduced];
  for (NSView *b in self.row.subviews.copy)
    [b removeFromSuperview];
  self.tiles = [NSMutableArray array];
  NSDictionary *look = C[@"looks"] [[C[@"look"] intValue]];
  NSColor *ink = rgb(look[@"accent"]);
  NSArray *colors = [C[@"themes"] [[C[@"theme"] intValue]] componentsSeparatedByString:@" "];
  if ([C[@"reverse"] boolValue])
    ids = [ids.reverseObjectEnumerator.allObjects mutableCopy];
  NSDictionary *metrics = A;
  if ([ids containsObject:@"live.left"]) {
    NSMutableDictionary *m = [A mutableCopy];
    m[@"live.left"] = m[@"live.right"] = @{@"w" : OPTIONS[@"canvasAIWidth"] ?: @1.55};
    for (NSString *uid in @[ @"m1", @"volume", @"brightness", @"clock" ])
      m[uid] = @{@"w" : @([A[uid][@"w"] doubleValue] * .73)};
    metrics = m;
  }
  if (self.floating && (!home || expanded)) {
    NSMutableDictionary *weights = [A mutableCopy];
    for (NSString *uid in @[ @"home", @"back", @"next", @"edit", @"hub" ]) {
      double weight = [uid isEqual:@"home"]   ? (expanded ? .5 : 1.48)
                      : [uid isEqual:@"next"] ? (quick ? 1 : .86)
                                              : .59;
      weights[uid] = @{@"w" : @(weight)};
    }
    if (expanded)
      weights[expanded] = @{@"w" : @6};
    metrics = weights;
  }
  if (R[@"wide"] || R[@"largeType"]) {
    NSMutableDictionary *larger = [metrics mutableCopy];
    for (NSString *uid in ids)
      if ([metrics[uid][@"w"] doubleValue] < 1.05)
        larger[uid] = @{@"w" : @1.05};
    metrics = larger;
  }
  double gap = [C[@"gap"] doubleValue], sum = 0, x = 0;
  for (NSString *uid in ids)
    sum += MAX(.5, [metrics[uid][@"w"] doubleValue]);
  double unit = (994 - gap * (ids.count - 1)) / sum;
  for (NSString *u in ids) {
    NSDictionary *a = A[u];
    if (EQ(@"live.left") || EQ(@"live.right"))
      a = @{@"label" : @"", @"kind" : @"context", @"color" : @0};
    if (!a)
      continue;
    double w = unit * MAX(.5, [metrics[u][@"w"] doubleValue]);
    Tile *b = [[Tile alloc] initWithFrame:NSMakeRect(round(x), 0, round(x + w) - round(x), 30)];
    x += w + gap;
    BOOL custom = [a[@"kind"] isEqual:@"level"];
    BOOL compact = self.floating && home && !expanded && (EQ(@"volume") || EQ(@"brightness"));
    if (!compact && (custom || EQ(@"volume") || EQ(@"brightness"))) {
      BOOL light = EQ(@"brightness") || [u hasPrefix:@"sun"];
      float z = level(light, NO, 0);

      if (z >= 0 && w >= 48) {
        NSSlider *slider = [RBControlRail new];
        Rail *cell = custom ? [Instrument new] : [Rail new];
        if (custom)
          ((Instrument *)cell).mode = u;
        cell.tint = self.floating && !custom ? rgb(light ? @"FFCB82" : @"8CD7FF") : ink;
        cell.precise = self.floating && !custom;
        slider.cell = cell;
        slider.target = self;
        slider.action = @selector(slid:);
        slider.minValue = light ? .04 : 0;
        slider.maxValue = 1;
        slider.floatValue = z;
        slider.tag = light ? 101 : 100;
        slider.continuous = YES;
        slider.frame = NSMakeRect(b.frame.origin.x + 21, 0, w - 23, 30);
        [slider setAccessibilityLabel:a[@"label"]];
        NSImageView *icon =
            [RBRailIcon imageViewWithImage:[NSImage imageWithSystemSymbolName:light ? @"sun.max.fill"
                                                                                    : @"speaker.wave.2.fill"
                                                     accessibilityDescription:a[@"label"]]];
        icon.frame = NSMakeRect(b.frame.origin.x, 4, 19, 22);
        icon.contentTintColor = light ? rgb(@"FFCC76") : ink;
        if (canvas.active && !custom) {
          NSColor *color = rgb(OPTIONS[ON("canvasMono") ? @"canvasAccent"
                                       : light          ? @"canvasSun"
                                                        : @"canvasSound"]);
          icon.contentTintColor = color;
          cell.tint = color;
        }
        [self.row addSubview:icon];
        [self.row addSubview:slider];
        if (expanded && !canvas.active && !self.reduced) {
          slider.wantsLayer = YES;
          CABasicAnimation *grow = [CABasicAnimation animationWithKeyPath:@"transform.scale.x"];
          grow.fromValue = @.26;
          grow.toValue = @1;
          grow.duration = .25 / MAX(.4, [C[@"speed"] doubleValue]);
          grow.timingFunction = [CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseOut];
          [slider.layer addAnimation:grow forKey:@"expand"];
        }
        continue;
      }
    }
    b.uid = u;
    b.target = self;
    b.action = @selector(hit:);
    b.bordered = NO;
    b.wantsLayer = YES;
    b.layer.cornerRadius = [C[@"radius"] doubleValue];
    b.layer.masksToBounds = YES;
    b.layer.backgroundColor = rgb(a[@"hex"] ?: colors [[a[@"color"] intValue]]).CGColor;
    b.font = [NSFont monospacedDigitSystemFontOfSize:[C[@"size"] doubleValue] weight:NSFontWeightSemibold];
    b.contentTintColor = NSColor.whiteColor;
    if ([C[@"contrast"] boolValue]) {
      b.layer.borderColor = NSColor.whiteColor.CGColor;
      b.layer.borderWidth = 1;
    }
    b.title = a[@"label"];
    if (custom || EQ(@"volume") || EQ(@"brightness"))
      b.title = @"Settings";
    if (([a[@"kind"] isEqual:@"app"] || [a[@"kind"] isEqual:@"folder"]) &&
        ![NSFileManager.defaultManager fileExistsAtPath:[a[@"value"] stringByExpandingTildeInPath]]) {
      b.enabled = NO;
      b.alphaValue = .38;
    }
    if (EQ(@"live11")) {
      b.history = [NSMutableArray array];
      b.effect = u;
      b.title = @"";
    }
    if ([b.title sizeWithAttributes:@{NSFontAttributeName : b.font}].width > w - 4)
      b.font = [NSFont systemFontOfSize:MAX(9, MIN(13, (w - 5) * 1.6 / MAX(1, b.title.length)))];
    [b setAccessibilityLabel:b.title];
    if ([a[@"kind"] isEqual:@"recent"]) {
      int r = [a[@"value"] intValue];
      NSString *app = self.recents.count > r ? self.recents[r] : nil;
      if (!app) {
        b.enabled = NO;
        b.title = @"—";
      }
      NSImage *im = app ? [NSWorkspace.sharedWorkspace iconForFile:app] : nil;
      im.size = NSMakeSize(24, 24);
      b.image = im;
    }
    if ([a[@"kind"] isEqual:@"app"]) {
      NSImage *im = [NSWorkspace.sharedWorkspace iconForFile:a[@"value"]];
      im.size = NSMakeSize(24, 24);
      b.image = im;
      if ([self.front isEqual:[[NSBundle bundleWithPath:a[@"value"]] bundleIdentifier]]) {
        b.layer.borderWidth = 1.5;
        b.layer.borderColor = NSColor.systemMintColor.CGColor;
      }
    }
    if ([a[@"icon"] length])
      b.image = [NSImage imageWithSystemSymbolName:a[@"icon"] accessibilityDescription:b.title];
    if ([C[@"theme"] intValue] == 20 && !a[@"hex"]) {
      BOOL nav = EQ(@"hub") || EQ(@"home") || EQ(@"edit") || EQ(@"back") || EQ(@"next");
      b.layer.backgroundColor = nav ? NSColor.blackColor.CGColor : rgb(look[@"bg"]).CGColor;
      b.contentTintColor = nav || EQ(@"m1") ? ink : NSColor.whiteColor;
      if (!home && !nav) {
        b.layer.borderColor = [ink colorWithAlphaComponent:.19].CGColor;
        b.layer.borderWidth = .6;
      }
    }
    if ([a[@"kind"] isEqual:@"art"]) {
      b.effect = u;
      b.ink = ink;
      b.title = @"";
      b.layer.backgroundColor = NSColor.blackColor.CGColor;
    }
    if (self.floating) {
      if (!a[@"hex"])
        b.layer.backgroundColor = NSColor.blackColor.CGColor;
      if (![C[@"contrast"] boolValue])
        b.layer.borderWidth = 0;
      b.animateTouch = !self.reduced;
      if (home && !expanded) {
        NSString *symbol = nil;
        NSColor *tint = rgb(@"E3EBF9");
        if (compact) {
          symbol = EQ(@"brightness") ? @"sun.max.fill" : @"speaker.wave.2.fill";
          b.meter = EQ(@"brightness") ? 1 : 2;
          b.reading = level(b.meter == 1, NO, 0);
          tint = rgb(EQ(@"brightness") ? @"FFD28B" : @"80D8FF");
          [b setAccessibilityLabel:a[@"label"]];
        } else if (EQ(@"m1")) {
          tint = rgb(@"93F2D1");
          NSString *profile = C[@"profiles"][self.front ?: @""];
          if ([C[@"contextKey"] boolValue] && profile && PAGES[profile] && ![profile isEqual:@"Home"]) {
            symbol = @"rectangle.stack.fill";
            b.toolTip = profile;
            [b setAccessibilityLabel:profile];
          }
        }
        if (symbol)
          b.image = [NSImage imageWithSystemSymbolName:symbol accessibilityDescription:b.accessibilityLabel];
        if (b.image) {
          b.contentTintColor = tint;
          if (!EQ(@"hub"))
            b.halo = tint;
          b.image = [b.image imageWithSymbolConfiguration:[NSImageSymbolConfiguration
                                                              configurationWithPointSize:16
                                                                                  weight:NSFontWeightMedium]]
                        ?: b.image;
        }
      }
    }
    if (b.image)
      b.imagePosition = NSImageOnly;
    if (self.floating && EQ(@"home"))
      b.image = [NSImage imageWithSystemSymbolName:@"chevron.left" accessibilityDescription:@"Home"];
    if (quick && !EQ(@"home")) {
      NSDictionary *symbols = @{
        @"@Launch" : @"square.grid.2x2",
        @"@Windows" : @"macwindow",
        @"@Capture" : @"viewfinder",
        @"@Focus" : @"moon",
        @"next" : @"ellipsis"
      };
      b.image = [NSImage imageWithSystemSymbolName:symbols[u] accessibilityDescription:nil];
      b.imagePosition = NSImageLeft;
      b.title = [@"  " stringByAppendingString:EQ(@"next")      ? @"More"
                                               : EQ(@"@Launch") ? @"Apps"
                                                                : a[@"label"]];
      [b setAccessibilityLabel:b.title];
      b.font = [NSFont systemFontOfSize:13 weight:NSFontWeightMedium];
      b.contentTintColor = rgb(@"98DCCD");
    }
    if (self.floating && !home)
      stylePageKey(b, a, self.page, quick, self.offset / lim + 1, (list.count + lim - 1) / lim,
                   [C[@"contrast"] boolValue]);
    if (EQ(@"pet") || EQ(@"wave") || EQ(@"target")) {
      b.effect = u;
      b.title = @"";
    }
    if (EQ(@"battery"))
      self.battery = b;
    if (EQ(@"clock"))
      self.clock = b;
    [self prepareTile:b];
    if ([a[@"kind"] isEqual:@"context"])
      [self paintLive:b];
    if (canvas.active) {
      b.explicitPanel = !self.floating || a[@"hex"] != nil;
      b.modelPick = self.ranked;
      if ([a[@"foreground"] length] == 6)
        b.customInk = rgb(a[@"foreground"]);
      if (b.layer.backgroundColor)
        b.panel = [NSColor colorWithCGColor:b.layer.backgroundColor];
      if (b.layer.borderWidth > 0 && b.layer.borderColor)
        b.outline = [NSColor colorWithCGColor:b.layer.borderColor];
      b.layer.backgroundColor = nil;
      b.layer.borderWidth = 0;
    }
    if (![self canUseControl:u]) {
      b.enabled = NO;
      b.reason = @"Unavailable on this Mac";
      b.alphaValue = .38;
    }
    [self.row addSubview:b];
    [self.tiles addObject:b];
  }
  BOOL connected = NO;
  if (!canvas.active && ON("connected") && !self.reduced && prior.count) {
    for (Tile *tile in self.tiles) {
      BOOL shared = NO;
      for (Tile *old in prior)
        if ([old.uid isEqual:tile.uid] && NSEqualRects(old.frame, tile.frame)) {
          shared = YES;
          connected = YES;
          break;
        }
      if (!shared) {
        CABasicAnimation *a = [CABasicAnimation animationWithKeyPath:@"opacity"];
        a.fromValue = @0;
        a.toValue = @1;
        a.duration = .2 / MAX(.4, [C[@"speed"] doubleValue]);
        [tile.layer addAnimation:a forKey:@"arrival"];
      }
    }
  }
  if (!canvas.active && !self.reduced && !connected) {
    CATransition *t = [CATransition animation];
    t.type = [C[@"motion"] isEqual:@"Slide"] ? kCATransitionPush : kCATransitionFade;
    if (self.floating && self.runtime[@"direction"]) {
      t.type = kCATransitionPush;
      t.subtype = self.runtime[@"direction"];
    }
    t.timingFunction = [CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseOut];
    t.duration = .21 / MAX(.4, [C[@"speed"] doubleValue]);
    [self.row.layer addAnimation:t forKey:@"page"];
  }
  [self.runtime removeObjectForKey:@"direction"];
  self.lastTick = 0;
  [self pulse];
}
- (void)slid:(NSSlider *)s {
  if (s.superview != self.row || self.resting || self.lockUntil)
    return;
  R[@"adjustedAt"] = @(now());
  [self rememberAdjustment:s];
  if (painted(s)) {
    [canvasOf(self.row) touchAt:NSMinX(s.frame) + NSMidX([(NSSliderCell *)s.cell knobRectFlipped:NO])];
    self.row.needsDisplay = YES;
  }
  if (level(s.tag == 101, YES, s.floatValue) < 0)
    [self flash:@"Device unavailable"];
}
- (void)pulse {
  [self smartTick];
  if (self.resting)
    return;
  double t = now();
  if (self.deadline && t >= self.deadline) {
    self.deadline = 0;
    self.remaining = 0;
    if (ON("focusFinish")) {
      if (!R[@"takingBreak"])
        R[@"breakUntil"] = @(t + 40);
      [self flash:R[@"takingBreak"] ? @"Break finished" : @"Focus complete"];
      [R removeObjectForKey:@"takingBreak"];
    } else {
      [self flash:@"Focus complete"];
      NSBeep();
    }
  }
  if (R[@"surface"] || self.resting || (!self.visible && self.lastTick))
    return;
  if (t - self.lastTick >= 1) {
    self.lastTick = t;
    [self tick];
    for (Tile *tile in self.tiles)
      if (tile.meter) {
        float reading = level(tile.meter == 1, NO, 0);
        if (reading != tile.reading) {
          tile.reading = reading;
          tile.needsDisplay = YES;
        }
      }
    if (self.tasks.count) {
      NSDictionary *task = self.tasks[self.taskIndex];
      V[@"taskNow"] =
          [NSString stringWithFormat:@"%@%@", [task[@"flag"] boolValue] ? @"★ " : @"", task[@"text"]];
    } else
      V[@"taskNow"] = @"Inbox empty";
    V[@"card"] = self.cards[self.cardIndex][self.flipped];
    V[@"cardCount"] = [NSString stringWithFormat:@"%d/%d", self.correct, self.attempts];
    for (NSView *s in self.row.subviews)
      if ([s isKindOfClass:NSSlider.class] && !NSEvent.pressedMouseButtons &&
          ![(NSControl *)s isHighlighted] && t - [R[@"adjustedAt"] doubleValue] > .5) {
        float z = level(s.tag == 101, NO, 0);
        if (z >= 0)
          [(NSSlider *)s setFloatValue:z];
      }
    self.fmt.dateFormat = @"h:mm a";
    V[@"live0"] = [self.fmt stringFromDate:NSDate.date];
    self.fmt.dateFormat = @"'Week' ww";
    V[@"live1"] = [self.fmt stringFromDate:NSDate.date];
    self.fmt.timeZone = [NSTimeZone timeZoneWithName:@"Asia/Tehran"];
    self.fmt.dateFormat = @"'THR' HH:mm";
    V[@"live2"] = [self.fmt stringFromDate:NSDate.date];
    self.fmt.timeZone = NSTimeZone.localTimeZone;
    self.fmt.dateFormat = @"HH:mm:ss";
    V[@"live3"] = [self.fmt stringFromDate:NSDate.date];
    V[@"live4"] = @[ @"Cool", @"Warm", @"Hot", @"Critical" ][NSProcessInfo.processInfo.thermalState];
    NSSet *on = [NSSet setWithArray:[self.tiles valueForKey:@"uid"]];
    if ([on intersectsSet:[NSSet setWithArray:@[ @"live5", @"live6", @"live7" ]]])
      network(V);
    if ([on intersectsSet:[NSSet setWithArray:@[ @"live8", @"live9", @"live10" ]]])
      powerInfo(V);
    self.fmt.calendar = [NSCalendar calendarWithIdentifier:NSCalendarIdentifierPersian];
    self.fmt.dateFormat = @"yyyy/MM/dd";
    V[@"persian"] = [self.fmt stringFromDate:NSDate.date];
    self.fmt.calendar = NSCalendar.currentCalendar;
    self.fmt.dateFormat = @"EEE d MMM";
    V[@"date"] = [self.fmt stringFromDate:NSDate.date];
    self.fmt.dateFormat = @"HH:mm";
    V[@"timer"] = duration(self.deadline ? ceil(self.deadline - t) : self.remaining);
    V[@"elapsed"] = duration(self.watchTotal + (self.watchStart ? t - self.watchStart : 0));
    V[@"pause"] = self.deadline ? @"Pause" : @"Resume";
    V[@"points"] = [NSString stringWithFormat:@"Hits %ld", self.score];
    V[@"count"] = [@(self.tally) stringValue];
    V[@"uptime"] = [NSString stringWithFormat:@"Up %ldm", (long)t / 60];
    if ([on containsObject:@"live11"] || [self.page isEqual:@"Mac"] ||
        [PAGES[self.page] containsObject:@"cpu"] || [PAGES[self.page] containsObject:@"disk"] ||
        [PAGES[self.page] containsObject:@"ram"]) {
      host_cpu_load_info_data_t c;
      mach_msg_type_number_t n = HOST_CPU_LOAD_INFO_COUNT;
      mach_port_t host = mach_host_self();
      if (host_statistics(host, HOST_CPU_LOAD_INFO, (host_info_t)&c, &n) == 0) {
        static unsigned old, idle;
        unsigned total = 0;
        for (int i = 0; i < CPU_STATE_MAX; i++)
          total += c.cpu_ticks[i];
        if (total != old)
          cpuFraction = 1. - (c.cpu_ticks[CPU_STATE_IDLE] - idle) / (double)(total - old);
        if (total != old)
          V[@"cpu"] =
              [NSString stringWithFormat:@"CPU %.0f%%",
                                         100 - 100. * (c.cpu_ticks[CPU_STATE_IDLE] - idle) / (total - old)];
        for (Tile *b in self.tiles)
          if (b.history && total != old) {
            [b.history addObject:@(100 - 100. * (c.cpu_ticks[CPU_STATE_IDLE] - idle) / (total - old))];
            if (b.history.count > 30)
              [b.history removeObjectAtIndex:0];
            b.needsDisplay = YES;
          }
        old = total;
        idle = c.cpu_ticks[CPU_STATE_IDLE];
      }
      vm_statistics64_data_t vm;
      n = HOST_VM_INFO64_COUNT;
      if (host_statistics64(host, HOST_VM_INFO64, (host_info64_t)&vm, &n) == 0)
        V[@"ram"] = [NSString stringWithFormat:@"Wired %.1fG", vm.wire_count * vm_page_size / 1e9];
      mach_port_deallocate(mach_task_self(), host);
      V[@"disk"] = [NSString
          stringWithFormat:@"Free %.0fG",
                           [[NSFileManager.defaultManager
                               attributesOfFileSystemForPath:root()
                                                       error:nil][NSFileSystemFreeSize] doubleValue] /
                               1e9];
    }
    for (Tile *b in self.tiles)
      if (V[b.uid])
        b.title = V[b.uid];
  }
  static double lastAmbient = 0;
  if (t - lastAmbient < .06)
    return;
  lastAmbient = t;
  if (!self.reduced)
    for (NSView *view in self.row.subviews)
      if ([view isKindOfClass:NSSlider.class]) {
        Instrument *cell = (Instrument *)[(NSSlider *)view cell];
        if ([cell isKindOfClass:Instrument.class] && ![cell.mode hasSuffix:@"Ticks"] &&
            ![cell.mode hasSuffix:@"Blocks"] && ![cell.mode hasSuffix:@"Glass"] &&
            ![cell.mode hasSuffix:@"Line"] && ![cell.mode hasSuffix:@"Glow"]) {
          cell.phase = t * [C[@"speed"] doubleValue];
          view.needsDisplay = YES;
        }
      }
  for (Tile *b in self.tiles)
    if (b.effect && !b.history && (!self.reduced || [b.effect isEqual:@"target"])) {
      b.phase = t * [C[@"speed"] doubleValue];
      b.needsDisplay = YES;
    }
}

- (void)shortcut:(NSString *)combo {
  if (!AXIsProcessTrusted()) {
    [self flash:@"Enable Accessibility"];
    return;
  }
  NSArray *names = [@"a s d f h g z x c v BT2 b q w e r y t 1 2 3 4 6 5 = 9 7 - 8 0 ] o u [ i p return l j ' "
                    @"k ; BS , / n m . tab space BT delete" componentsSeparatedByString:@" "];
  NSDictionary *extra = @{
    @"esc" : @53,
    @"F5" : @96,
    @"F9" : @101,
    @"F10" : @109,
    @"F11" : @103,
    @"F12" : @111,
    @"home" : @115,
    @"end" : @119,
    @"left" : @123,
    @"right" : @124,
    @"down" : @125,
    @"up" : @126,
    @"pageup" : @116,
    @"pagedown" : @121
  };
  NSString *k = [combo substringFromIndex:combo.length - 1];
  for (NSString *s in [names arrayByAddingObjectsFromArray:extra.allKeys])
    if (s.length > 1 && [combo hasSuffix:s])
      k = s;
  NSString *mods = [combo substringToIndex:combo.length - k.length];
  NSInteger code = extra[k] ? [extra[k] intValue] : [names indexOfObject:k.lowercaseString];
  if (code > 127)
    return;
  CGEventFlags flags = ([mods containsString:@"c"] ? kCGEventFlagMaskCommand : 0) |
                       ([mods containsString:@"x"] ? kCGEventFlagMaskControl : 0) |
                       ([mods containsString:@"o"] ? kCGEventFlagMaskAlternate : 0) |
                       ([mods containsString:@"s"] ? kCGEventFlagMaskShift : 0);
  for (int i = 1; i >= 0; i--) {
    CGEventRef e = CGEventCreateKeyboardEvent(NULL, code, i);
    CGEventSetFlags(e, flags);
    CGEventPost(kCGHIDEventTap, e);
    CFRelease(e);
  }
}
- (void)clip:(int)i {
  NSPasteboard *p = NSPasteboard.generalPasteboard;
  NSString *s = [p stringForType:NSPasteboardTypeString];
  if (i < 17 && !s) {
    [self flash:@"Copy text first"];
    return;
  }
  NSArray *lines = [s componentsSeparatedByString:@"\n"];
  NSString *r = nil;
  switch (i) {
  case 0:
    r = s.lowercaseString;
    break;
  case 1:
    r = s.uppercaseString;
    break;
  case 2:
    r = s.capitalizedString;
    break;
  case 3:
    r = [s stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
    break;
  case 4:
    r = [[[NSOrderedSet orderedSetWithArray:lines] array] componentsJoinedByString:@"\n"];
    break;
  case 5:
    r = [lines componentsJoinedByString:@", "];
    break;
  case 6:
    r = [s stringByReplacingOccurrencesOfString:@"," withString:@"\n"];
    break;
  case 7:
    r = [s stringByReplacingOccurrencesOfString:@"\t" withString:@"    "];
    break;
  case 8: {
    NSURLComponents *c = [NSURLComponents componentsWithString:s];
    if (!c.host)
      return;
    NSMutableArray *a = [NSMutableArray array];
    for (NSURLQueryItem *q in c.queryItems)
      if (![q.name hasPrefix:@"utm_"] && ![q.name isEqual:@"fbclid"] && ![q.name isEqual:@"gclid"])
        [a addObject:q];
    c.queryItems = a.count ? a : nil;
    r = c.string;
    break;
  }
  case 9:
  case 10: {
    NSString *digits = @"۰۱۲۳۴۵۶۷۸۹";
    r = s;
    for (int j = 0; j < 10; j++) {
      NSString *a = [@(j) stringValue], *b = [digits substringWithRange:NSMakeRange(j, 1)];
      r = [r stringByReplacingOccurrencesOfString:i == 9 ? b : a withString:i == 9 ? a : b];
    }
    break;
  }
  case 11:
    r = [[s stringByReplacingOccurrencesOfString:@"ي"
                                      withString:@"ی"] stringByReplacingOccurrencesOfString:@"ك"
                                                                                 withString:@"ک"];
    break;
  case 12:
  case 13:
  case 16: {
    NSInteger n = 0;
    for (NSString *w in
         [s componentsSeparatedByCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet])
      if (w.length)
        n++;
    [self flash:[NSString stringWithFormat:@"%ld %@",
                                           i == 12   ? n
                                           : i == 13 ? s.length
                                                     : lines.count,
                                           @[ @"words", @"chars", @"", @"", @"lines" ][i - 12]]];
    return;
  }
  case 14:
    r = [lines.reverseObjectEnumerator.allObjects componentsJoinedByString:@"\n"];
    break;
  case 15:
    r = [[lines sortedArrayUsingSelector:@selector(localizedStandardCompare:)]
        componentsJoinedByString:@"\n"];
    break;
  case 17:
    r = V[@"date"];
    break;
  case 18:
    r = [self.fmt stringFromDate:NSDate.date];
    break;
  case 19:
    r = V[@"persian"];
    break;
  }
  if (r) {
    [p clearContents];
    [p setString:r forType:NSPasteboardTypeString];
    [self flash:@"Copied"];
  }
}
- (void)hit:(Tile *)b {
  NSString *u = b.uid;
  NSDictionary *a = A[u];
  NSString *k = a[@"kind"], *v = a[@"value"];
  if (self.lockUntil > now() || self.resting || !b.enabled || (b.superview && b.superview != self.row))
    return;
  if (b.recommendation) {
    [self performRecommendation:b];
    return;
  }
  if (b.reason) {
    [self message:b.reason];
    return;
  }
  if (b == R[@"undoTile"]) {
    level([R[@"undoKey"] isEqual:@"light"], YES, [R[@"undoValue"] floatValue]);
    [self forgetAdjustment];
    [self render];
    return;
  }
  if ([k isEqual:@"smart"]) {
    [self chooseTool:v];
    return;
  }
  NSDictionary *alias = a[@"alias"] ? A[a[@"alias"]] : nil;
  if (alias)
    u = a[@"alias"];
  if (self.floating && [self.page isEqual:@"Home"] && !self.runtime[@"expanded"]) {
    if (EQ(@"brightness") || EQ(@"volume")) {
      if (level(EQ(@"brightness"), NO, 0) < 0) {
        [self go:@"Settings"];
        return;
      }
      R[@"adjustedAt"] = @(now());
      self.runtime[@"expanded"] = u;
      [self render];
      return;
    }
    if (EQ(@"m1") && [C[@"contextKey"] boolValue] && b.toolTip && PAGES[b.toolTip]) {
      [self go:b.toolTip];
      return;
    }
  }
  if (painted(b)) {
    if (now() - canvasOf(self.row).lastPress > .2)
      [canvasOf(self.row) touchAt:NSMidX(b.frame)];
  } else if (!self.reduced && [C[@"motion"] isEqual:@"Ripple"]) {
    CALayer *dot = [CALayer layer];
    dot.frame = CGRectMake(b.bounds.size.width / 2 - 5, 10, 10, 10);
    dot.cornerRadius = 5;
    dot.backgroundColor = NSColor.whiteColor.CGColor;
    dot.opacity = 0;
    [b.layer addSublayer:dot];
    CABasicAnimation *z = [CABasicAnimation animationWithKeyPath:@"transform.scale"];
    z.fromValue = @.2;
    z.toValue = @(b.bounds.size.width / 8);
    CABasicAnimation *f = [CABasicAnimation animationWithKeyPath:@"opacity"];
    f.fromValue = @.55;
    f.toValue = @0;
    CAAnimationGroup *g = [CAAnimationGroup animation];
    g.animations = @[ z, f ];
    g.duration = .36 / [C[@"speed"] doubleValue];
    [dot addAnimation:g forKey:@"ink"];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC), dispatch_get_main_queue(), ^{
      [dot removeFromSuperlayer];
    });
  } else if (!self.reduced) {
    CABasicAnimation *anim = [CABasicAnimation animationWithKeyPath:@"opacity"];
    anim.fromValue = @.35;
    anim.toValue = @1;
    anim.duration = .31 / [C[@"speed"] doubleValue];
    [b.layer addAnimation:anim forKey:@"tap"];
  }
  if ([k isEqual:@"utility"]) {
    [self advanced:u];
    return;
  }
  if ([k isEqual:@"recent"]) {
    int r = [v intValue];
    NSString *app =
        self.recents.count > r ? self.recents[r] : A[[NSString stringWithFormat:@"a%d", r]][@"value"];
    [NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:app]];
    return;
  }
  if (EQ(@"weather")) {
    [NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:@"/System/Applications/Weather.app"]];
    return;
  }
  if ([k isEqual:@"level"] || EQ(@"volume") || EQ(@"brightness")) {
    [self go:@"Settings"];
    return;
  }
  if (EQ(@"live7")) {
    NSPasteboard *p = NSPasteboard.generalPasteboard;
    [p clearContents];
    [p setString:V[u] ?: @"" forType:NSPasteboardTypeString];
    [self flash:@"Copied IP"];
    return;
  }
  if (EQ(@"octup") || EQ(@"octdown")) {
    self.octave = MIN(3, MAX(-3, self.octave + (EQ(@"octup") ? 1 : -1)));
    [self flash:[NSString stringWithFormat:@"Oct %ld", 4 + self.octave]];
    return;
  }
  if ([k isEqual:@"note"]) {
    tone([v intValue] + 12 * (int)self.octave);
    return;
  }
  if ([k isEqual:@"art"]) {
    [self go:v];
    return;
  }
  if ([k isEqual:@"page"]) {
    if ([self.page isEqual:@"hub"] && ON("returnSpot"))
      R[@"origin"] = @[ v, @(self.offset), R[@"allPages"] ?: @NO ];
    [self go:v];
    return;
  }
  if ([k isEqual:@"app"] || [k isEqual:@"folder"]) {
    [NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:v.stringByExpandingTildeInPath]];
    return;
  }
  if ([k isEqual:@"url"]) {
    [NSWorkspace.sharedWorkspace openURL:[NSURL URLWithString:v]];
    return;
  }
  if ([k isEqual:@"media"]) {
    b.tag = 7 + [v intValue];
    [self tap:b];
    return;
  }
  if ([k isEqual:@"key"]) {
    NSString *group = [u componentsSeparatedByString:@"."].firstObject;
    NSDictionary *targets = load(@"default.json")[@"profiles"];
    NSString *bundle = load(@"optional.json")[group][@"bundle"];
    if (bundle && ![NSWorkspace.sharedWorkspace.frontmostApplication.bundleIdentifier isEqual:bundle]) {
      [self flash:[@"Open " stringByAppendingString:group]];
      return;
    }
    if ([targets.allValues containsObject:group] &&
        ![targets[NSWorkspace.sharedWorkspace.frontmostApplication.bundleIdentifier ?: @""] isEqual:group]) {
      [self flash:[@"Open " stringByAppendingString:group]];
      return;
    }
    [self shortcut:v];
    return;
  }
  if ([k isEqual:@"clip"]) {
    [self clip:[v intValue]];
    return;
  }
  if ([k isEqual:@"text"]) {
    NSPasteboard *p = NSPasteboard.generalPasteboard;
    [p clearContents];
    [p setString:v forType:NSPasteboardTypeString];
    [self flash:@"Copied"];
    return;
  }
  if ([k isEqual:@"shortcut"]) {
    NSURLComponents *c = [NSURLComponents componentsWithString:@"shortcuts://run-shortcut"];
    c.queryItems = @[ [NSURLQueryItem queryItemWithName:@"name" value:v] ];
    [NSWorkspace.sharedWorkspace openURL:c.URL];
    return;
  }
  if (EQ(@"home") && [R[@"origin"][0] isEqual:self.page] && ON("returnSpot")) {
    NSArray *origin = R[@"origin"];
    [R removeObjectForKey:@"origin"];
    self.lastPage = self.page;
    self.page = @"hub";
    self.offset = [origin[1] integerValue];
    if ([origin[2] boolValue])
      R[@"allPages"] = @YES;
    [self render];
    for (Tile *tile in self.tiles)
      if ([A[tile.uid][@"value"] isEqual:origin[0]]) {
        [tile highlight:YES];
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 300 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
          [tile highlight:NO];
        });
      }
    return;
  }
  if (EQ(@"hub") || EQ(@"home")) {
    [self go:EQ(@"home") ? @"Home" : @"hub"];
    return;
  }
  if (self.floating && [self.page isEqual:@"hub"] && !self.runtime[@"allPages"] && EQ(@"next")) {
    self.runtime[@"allPages"] = @YES;
    self.offset = 0;
    [self render];
    return;
  }
  if (EQ(@"back") || EQ(@"next")) {
    NSInteger n = [self.page isEqual:@"hub"] ? [PAGES count] : [PAGES[self.page] count],
              m = [self.page isEqual:@"Home"] ? 16 : [self pageSize];
    BOOL forward = EQ(@"next") != [C[@"reverse"] boolValue];
    self.runtime[@"direction"] = forward ? kCATransitionFromRight : kCATransitionFromLeft;
    self.offset += EQ(@"next") ? m : -m;
    if (self.offset < 0)
      self.offset = ((n - 1) / m) * m;
    [self render];
    return;
  }
  if (EQ(@"edit")) {
    if (PAGES[self.page]) {
      self.runtime[@"editPage"] = self.page;
      if (self.runtime[@"webReady"])
        [self editCurrentPage];
    }
    [self studioOpen];
    return;
  }

  if (EQ(@"auto") || EQ(@"theme")) {
    NSMutableDictionary *d = [C mutableCopy];
    if (EQ(@"auto")) {
      d[@"auto"] = @(![C[@"auto"] boolValue]);
      [self flash:[d[@"auto"] boolValue] ? @"Auto on" : @"Auto off"];
    } else
      d[@"theme"] = @(([C[@"theme"] intValue] + 1) % [C[@"themes"] count]);
    self.cfg = d;
    [[NSJSONSerialization dataWithJSONObject:d options:0
                                       error:nil] writeToFile:path(@"settings.json") atomically:YES];
    [self render];
    return;
  }
  if (EQ(@"clock") || EQ(@"date") || EQ(@"persian"))
    [self go:@"Calendar"];
  if (EQ(@"battery"))
    [self go:@"Mac"];
  if (EQ(@"cpu") || EQ(@"ram") || EQ(@"disk") || EQ(@"uptime"))
    [NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:A[@"a13"][@"value"]]];
  if (EQ(@"start") || EQ(@"short") || EQ(@"long"))
    self.deadline = now() + 60 * (EQ(@"start") ? [C[@"focus"] intValue] : EQ(@"short") ? 5 : 15);
  if (EQ(@"pause") || EQ(@"timer")) {
    if (self.deadline) {
      self.remaining = MAX(0, self.deadline - now());
      self.deadline = 0;
    } else
      self.deadline = now() + MAX(1, self.remaining);
  }
  if (EQ(@"plus") || EQ(@"minus")) {
    double delta = EQ(@"plus") ? 300 : -300;
    if (self.deadline)
      self.deadline = MAX(now() + 1, self.deadline + delta);
    else
      self.remaining = MAX(1, self.remaining + delta);
  }
  if (EQ(@"reset")) {
    self.deadline = 0;
    self.remaining = [C[@"focus"] intValue] * 60;
  }
  if (EQ(@"watch") || EQ(@"elapsed")) {
    if (self.watchStart) {
      self.watchTotal += now() - self.watchStart;
      self.watchStart = 0;
    } else
      self.watchStart = now();
  }
  if (EQ(@"lap"))
    [self flash:V[@"elapsed"]];
  if (EQ(@"clear"))
    self.watchStart = self.watchTotal = 0;
  if (EQ(@"roll") || EQ(@"dice"))
    V[@"dice"] = [NSString stringWithFormat:@"⚄  %u", arc4random_uniform(6) + 1];
  if (EQ(@"target")) {
    if (fabs(sin(b.phase * 3)) < .1225) {
      self.score++;
      [self flash:@"Hit!"];
    } else
      [self flash:@"Miss"];
  }
  if (EQ(@"points"))
    self.score = 0;
  if (EQ(@"pet"))
    NSBeep();
  if (EQ(@"wave"))
    [self go:@"Play"];
  if (EQ(@"bpm") || EQ(@"tempo")) {
    double d = now() - self.lastBeat;
    self.lastBeat = now();
    V[@"tempo"] = d > .15 && d < 3 ? [NSString stringWithFormat:@"%.0f bpm", 60 / d] : @"Tap again";
  }
  if (EQ(@"plusCount"))
    self.tally++;
  if (EQ(@"minusCount"))
    self.tally--;
  if (EQ(@"count"))
    self.tally = 0;
  self.lastTick = 0;
  [self pulse];
}
- (void)activated:(NSNotification *)n {
  NSRunningApplication *app = NSWorkspace.sharedWorkspace.frontmostApplication;
  if (app.bundleURL.path && app.activationPolicy == NSApplicationActivationPolicyRegular) {
    [self.recents removeObject:app.bundleURL.path];
    [self.recents insertObject:app.bundleURL.path atIndex:0];
    if (self.recents.count > 4)
      [self.recents removeLastObject];
  }
  if ([OPTIONS[@"excludedApps"] containsObject:self.front ?: @""] ||
      [OPTIONS[@"excludedApps"] containsObject:app.bundleIdentifier ?: @""] || self.livePaused)
    [self resetClipboardSignal];
  self.front = app.bundleIdentifier ?: @"";
  if (R[@"privateMode"])
    return;
  if ([@[ @"AI toolbar", @"AI templates", @"Scrub", @"Name preview", @"Link preview" ]
          containsObject:R[@"surface"] ?: @""]) {
    [self resetInteraction];
    [self baseStrip];
  }
  if (self.resting)
    return;
  if ((R[@"frozen"] || R[@"activeTouch"] || self.lockUntil) && !R[@"talkGuard"]) {
    R[@"deferredActivation"] = @YES;
    return;
  }
  if (self.pairPID && self.pairPID != app.processIdentifier) {
    self.sample = nil;
    self.suggestedWords = nil;
    self.contextID = nil;
    for (Tile *b in self.tiles)
      if (b.recommendation) {
        b.hidden = YES;
        b.enabled = NO;
      }
    self.row.needsDisplay = YES;
    self.pairPID = 0;
  }
  [self updateContext];
  if (R[@"talkGuard"] && ![self.front isEqual:@"us.zoom.xos"])
    [self baseStrip];
  if (R[@"workActive"] && ![self.front isEqual:NSBundle.mainBundle.bundleIdentifier] && ON("autoReturn") &&
      !R[@"activeTouch"])
    [self baseStrip];
  if (R[@"surface"] || R[@"frozen"] || R[@"activeTouch"])
    return;
  if (ON("suggest") && [self.page isEqual:@"Home"] && ![C[@"auto"] boolValue]) {
    for (Tile *tile in self.tiles)
      if ([tile.uid isEqual:@"hub"]) {
        BOOL has = [OPTIONS[@"tools"] containsObject:self.suggestion];
        [self contextualIcon:tile];
        tile.halo = has ? rgb(@"88ECC5") : nil;
        tile.contentTintColor = tile.halo ?: NSColor.whiteColor;
        tile.accessibilityLabel = has ? [@"Hold for " stringByAppendingString:self.suggestion] : @"Pages";
        tile.needsDisplay = YES;
      }
  }
  if ([C[@"auto"] boolValue] && ![self.front isEqual:NSBundle.mainBundle.bundleIdentifier])
    [self go:C[@"profiles"][self.front] ?: @"Home"];
  else if ([self.page isEqual:@"Home"] &&
           ([PAGES[@"Home"] containsObject:@"a0"] || [PAGES[@"Home"] containsObject:@"recent0"]))
    [self render];
}
- (void)startUI {
  self.recents = [NSMutableArray arrayWithArray:@[
    @"/System/Library/CoreServices/Finder.app", @"/Applications/Safari.app",
    @"/System/Applications/Utilities/Terminal.app"
  ]];
  self.tasks = [load(@"tasks.json") mutableCopy] ?: [NSMutableArray array];
  self.cards = [@[ @[ @"List files", @"ls" ], @[ @"Current directory", @"pwd" ], @[ @"Show date", @"date" ] ]
      mutableCopy];
  [[NSFileManager defaultManager] createDirectoryAtPath:root()
                            withIntermediateDirectories:YES
                                             attributes:nil
                                                  error:nil];
  self.runtime = [NSMutableDictionary dictionary];
  [self loadGuardedSettings];
  if (!self.cfg) {
    [NSApp terminate:nil];
    return;
  }
  self.values = [NSMutableDictionary dictionary];
  self.remaining = [C[@"focus"] intValue] * 60;
  self.row = [[RBCanvas alloc] initWithFrame:NSMakeRect(0, 0, 994, 30)];
  self.row.wantsLayer = YES;
  [self.row.widthAnchor constraintEqualToConstant:994].active = YES;
  [self.row.heightAnchor constraintEqualToConstant:30].active = YES;
  self.row.appearance = [NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
  [self go:C[@"startup"] ?: @"Home"];
  [self registerLive];
  RBWeak;
  self.row.allowedTouchTypes = NSTouchTypeMaskDirect;
  canvasOf(self.row).miss = ^{
    [owner missedTarget];
  };
  [self registerActions];
  [self registerPermissions];
  if ([NSUserDefaults.standardUserDefaults boolForKey:@"RequestAccessibilityOnce"]) {
    [NSUserDefaults.standardUserDefaults removeObjectForKey:@"RequestAccessibilityOnce"];
    if (!AXIsProcessTrusted())
      [self performSelector:@selector(requestContext) withObject:nil afterDelay:1];
  }
  [self activated:nil];
  [NSTimer scheduledTimerWithTimeInterval:.18
                                  repeats:YES
                                    block:^(NSTimer *t) {
                                      if (now() >= self.nextProbe) {
                                        self.nextProbe = now() + (self.watchingText ? .16 : .68);
                                        [self automationTick];
                                        [self updateContext];
                                      }
                                    }];
  [NSWorkspace.sharedWorkspace.notificationCenter addObserver:self
                                                     selector:@selector(activated:)
                                                         name:NSWorkspaceDidActivateApplicationNotification
                                                       object:nil];
  [NSTimer scheduledTimerWithTimeInterval:.04
                                  repeats:YES
                                    block:^(NSTimer *t) {
                                      [self pulse];
                                    }];
}
