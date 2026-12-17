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
  NSData *d = [NSData
      dataWithContentsOfFile:[@[ @"default.json", @"optional.json", @"catalog.json" ] containsObject:s]
                                 ? resource(s)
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
@interface Tile : NSButton
@property NSString *uid;
@property NSColor *ink;
@property NSString *effect;
@property NSMutableArray *history;
@property double phase;
@end
@implementation Tile
- (void)drawRect:(NSRect)dirty {
  [super drawRect:dirty];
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
@interface Ribbon () <WKScriptMessageHandler>
@property NSDictionary *cfg;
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
@end
#define EQ(s) [u isEqual:s]
#define C self.cfg
#define A self.cfg[@"actions"]
#define V self.values
#define PAGES self.cfg[@"pages"]
#import "frames.h"
#import "modules.h"
#import "recovery.h"
#import "tools.h"
#import "touch.h"
@implementation Ribbon
#import "interaction.h"
#import "library.h"
#import "utility.h"
#import "wake.h"
#import "workflows.h"

- (BOOL)reduced {
  return (OPT("lowPower") && NSProcessInfo.processInfo.lowPowerModeEnabled) || [C[@"reduce"] boolValue] ||
         NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion;
}
- (void)flash:(NSString *)msg {
  self.status.button.title = msg;
  [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(unflash) object:nil];
  [self performSelector:@selector(unflash) withObject:nil afterDelay:2];
}
- (void)unflash {
  self.status.button.title = @"";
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
  if (!m.frameInfo.mainFrame || ![m.frameInfo.request.URL.path isEqual:resource(@"studio.html")])
    return;
  if ([m.body isEqual:@"screenInfo"]) {
    NSScreen *screen = self.studio.screen ?: NSScreen.mainScreen;
    CGSize mm = CGDisplayScreenSize([screen.deviceDescription[@"NSScreenNumber"] unsignedIntValue]);
    if (mm.width > 0)
      [self.web
          callAsyncJavaScript:@"calibration=factor;const "
                              @"sc=document.getElementById('calibrate');if(sc){sc.value=factor;sc.oninput()}"
                    arguments:@{@"factor" : @(217 * screen.frame.size.width / mm.width / 994)}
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
  if ([m.body isEqual:@"print"]) {
    [self.web printOperationWithPrintInfo:NSPrintInfo.sharedPrintInfo].showsPrintPanel = YES;
    [[self.web printOperationWithPrintInfo:NSPrintInfo.sharedPrintInfo] runOperation];
    return;
  }
  if ([m.body isEqual:@"test"]) {
    [self plusAction:@"tapTest"];
    return;
  }
  if ([m.body isEqual:@"mirror"]) {
    [self mirrorOpen];
    return;
  }
  if ([m.body isEqual:@"status"]) {
    [self statusReport:YES];
    return;
  }
  if ([m.body isEqual:@"load"]) {
    NSString *json =
        [[NSString alloc] initWithData:[NSJSONSerialization dataWithJSONObject:@[
                            C, load(@"default.json"), load(@"catalog.json"), load(@"optional.json")
                          ]
                                                                       options:0
                                                                         error:nil]
                              encoding:4];
    [self.web evaluateJavaScript:[NSString stringWithFormat:@"init(...%@)", json]
               completionHandler:^(id r, NSError *e) {
                 self.runtime[@"webReady"] = @YES;
                 if (self.runtime[@"section"]) {
                   NSString *name = self.runtime[@"section"];
                   [self.runtime removeObjectForKey:@"section"];
                   [self openSection:name];
                 }
               }];
    return;
  }
  if (![m.body isKindOfClass:NSDictionary.class])
    return;
  NSDictionary *cfg = m.body[@"cfg"];
  if (!cfg[@"pages"][@"Home"])
    return;
  if (!storeConfig(cfg)) {
    [self flash:@"Save failed"];
    return;
  }
  if (self.safeMode)
    self.pausedAutomation = NO;
  self.safeMode = NO;
  [self.runtime removeObjectForKey:@"layout"];
  self.cfg = cfg;
  self.generation++;
  [self go:m.body[@"page"]];
  if (!self.visible)
    [self show];
  [self success];
  [self.web evaluateJavaScript:@"saved()" completionHandler:nil];
}
- (void)go:(NSString *)p {
  if (self.page && ![self.page isEqual:p] && ![self.page isEqual:@"hub"])
    self.lastPage = self.page;
  self.page = p;
  self.offset = 0;
  [self render];
}
- (void)render {
  if (!self.row)
    return;
  NSMutableArray *ids = [NSMutableArray arrayWithObject:[self.page isEqual:@"Home"] ? @"hub" : @"home"];
  NSArray *list = PAGES[self.page];
  if ([self.page isEqual:@"Home"] && self.runtime[@"layout"])
    list = self.runtime[@"layout"];
  if (self.safeMode && [self.page isEqual:@"Home"])
    list = @[ @"m1", @"m5", @"m7", @"m6", @"clock" ];
  BOOL hub = [self.page isEqual:@"hub"], home = [self.page isEqual:@"Home"];
  if (hub) {
    NSMutableArray *a = [NSMutableArray array];
    for (NSString *n in [[PAGES allKeys] sortedArrayUsingSelector:@selector(localizedStandardCompare:)])
      [a addObject:[@"@" stringByAppendingString:n]];
    list = a;
  }
  if (!home && !hub)
    [ids addObject:@"hub"];
  NSInteger lim = home ? 16 : [C[@"limit"] intValue];
  if (self.offset >= list.count)
    self.offset = 0;
  if (list.count > lim)
    [ids addObject:@"back"];
  if (list.count)
    [ids addObjectsFromArray:[list subarrayWithRange:NSMakeRange(self.offset,
                                                                 MIN(lim, list.count - self.offset))]];
  if (list.count > lim)
    [ids addObject:@"next"];
  if (!self.safeMode) {
    int loc = 1;
    for (NSString *k in C[@"pins"]) {
      [ids removeObject:k];
      if (A[k])
        [ids insertObject:k atIndex:MIN(ids.count, loc++)];
    }
    if (self.runtime[@"task"] && ![ids containsObject:@"taskNow"])
      [ids addObject:@"taskNow"];
  }
  if (![ids containsObject:@"edit"])
    [ids addObject:@"edit"];
  for (NSView *b in self.row.subviews.copy)
    [b removeFromSuperview];
  self.tiles = [NSMutableArray array];
  NSDictionary *look = C[@"looks"] [[C [@"look"] intValue]];
  NSColor *ink = self.accent ?: rgb(look[@"accent"]);
  NSArray *colors = [C[@"themes"] [[C [@"theme"] intValue]] componentsSeparatedByString:@" "];
  if ([C[@"reverse"] boolValue])
    ids = [ids.reverseObjectEnumerator.allObjects mutableCopy];
  NSArray *frames = framesFor(ids, A, self.safeMode ? @[] : C[@"pins"], [C[@"gap"] doubleValue],
                              self.safeMode ? 0 : NUM("dead"), NUM("gapAt"), self.safeMode ? 0 : NUM("grid"),
                              [C[@"reverse"] boolValue]);
  NSInteger pos = 0;
  for (NSString *u in ids) {
    NSRect frame = [frames[pos++] rectValue];
    NSDictionary *a = A[u];
    if (!a)
      continue;
    Tile *b = [[Tile alloc] initWithFrame:frame];
    double w = b.frame.size.width;
    if ([a[@"kind"] isEqual:@"blank"])
      continue;
    if ([a[@"kind"] isEqual:@"range"]) {
      [self addRange:u frame:b.frame];
      continue;
    }
    BOOL custom = [a[@"kind"] isEqual:@"level"];
    if (custom || EQ(@"volume") || EQ(@"brightness")) {
      BOOL light = EQ(@"brightness") || [u hasPrefix:@"sun"];
      float z = level(light, NO, 0);

      if (z >= 0 && w >= 48) {
        LevelSlider *slider = [LevelSlider new];
        NSMutableDictionary *sliderOptions = [PREF mutableCopy];
        sliderOptions[@"reduce"] = @(self.reduced);
        slider.prefs = sliderOptions;
        slider.allowedTouchTypes = NSTouchTypeMaskDirect;
        Rail *cell = custom ? [Instrument new] : [Rail new];
        if (custom)
          ((Instrument *)cell).mode = u;
        cell.tint = ink;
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
            [NSImageView imageViewWithImage:[NSImage imageWithSystemSymbolName:light ? @"sun.max.fill"
                                                                                     : @"speaker.wave.2.fill"
                                                      accessibilityDescription:a[@"label"]]];
        icon.frame = NSMakeRect(b.frame.origin.x, 4, 19, 22);
        icon.contentTintColor = light ? rgb(@"FFCC76") : ink;
        [self.row addSubview:icon];
        [self.row addSubview:slider];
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
    b.layer.backgroundColor = rgb(a[@"hex"] ?: colors [[a [@"color"] intValue]]).CGColor;
    b.font = [NSFont monospacedDigitSystemFontOfSize:[C[@"size"] doubleValue] weight:NSFontWeightSemibold];
    b.contentTintColor = NSColor.whiteColor;
    if ([C[@"contrast"] boolValue] || [C[@"pins"] containsObject:u]) {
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
      BOOL nav = EQ(@"hub") || EQ(@"home") || EQ(@"hide") || EQ(@"edit") || EQ(@"back") || EQ(@"next");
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
    if (b.image)
      b.imagePosition = NSImageOnly;
    if (EQ(@"pet") || EQ(@"wave") || EQ(@"target")) {
      b.effect = u;
      b.title = @"";
    }
    if (EQ(@"battery"))
      self.battery = b;
    if (EQ(@"clock"))
      self.clock = b;
    if ([self needsHold:u] || ([a[@"kind"] isEqual:@"media"] && [a[@"value"] intValue] >= 3)) {
      NSPressGestureRecognizer *g = [[NSPressGestureRecognizer alloc] initWithTarget:self
                                                                              action:@selector(holdAction:)];
      g.allowedTouchTypes = NSTouchTypeMaskDirect;
      g.minimumPressDuration = [a[@"hold"] doubleValue] ?: NUM("hold");
      [b addGestureRecognizer:g];
    }
    if (self.masked &&
        [@[ @"app", @"folder", @"recent", @"text", @"shortcut", @"url" ] containsObject:a[@"kind"]]) {
      b.image = nil;
      b.title = @"•••";
    }
    [self.row addSubview:b];
    [self.tiles addObject:b];
  }
  self.progress = [[NSProgressIndicator alloc] initWithFrame:NSMakeRect(0, 0, 994, 2)];
  self.progress.indeterminate = NO;
  self.progress.doubleValue = 100;
  self.progress.hidden = YES;
  [self.row addSubview:self.progress];
  [self keyboardRowUpdate];
  if (!self.reduced) {
    CATransition *t = [CATransition animation];
    t.type = [C[@"motion"] isEqual:@"Slide"] ? kCATransitionPush : kCATransitionFade;
    t.duration = .19 / [C[@"speed"] doubleValue];
    [self.row.layer addAnimation:t forKey:@"page"];
  }
  self.lastTick = 0;
  [self pulse];
}
- (void)slid:(NSSlider *)s {
  if (level(s.tag == 101, YES, s.floatValue) < 0)
    [self flash:@"Device unavailable"];
}
- (void)pulse {
  double t = now();
  if (self.deadline && t >= self.deadline) {
    self.deadline = 0;
    self.remaining = 0;
    [self ring];
    self.started = 0;
    if (self.intervals.count) {
      self.started = t;
      self.deadline = t + [self.intervals.firstObject doubleValue];
      [self.intervals removeObjectAtIndex:0];
    }
  }
  if (self.looping && self.player.rate > 0 && CMTimeGetSeconds(self.player.currentTime) >= self.mediaB)
    [self seekTo:self.mediaA];
  if (self.resting || (!self.visible && self.lastTick))
    return;
  if (t - self.lastTick >= 1) {
    self.lastTick = t;
    [self tick];
    [self toolTick];
    if (self.tasks.count) {
      NSDictionary *task = self.runtime[@"task"] ?: self.tasks[self.taskIndex];
      V[@"taskNow"] =
          [NSString stringWithFormat:@"%@%@", [task[@"flag"] boolValue] ? @"★ " : @"", task[@"text"]];
    } else
      V[@"taskNow"] = @"Inbox empty";
    if (self.masked || OPT("hideTitles"))
      V[@"taskNow"] =
          self.tasks.count ? (self.runtime[@"task"] ? @"Pinned task" : @"Show task") : @"Inbox empty";
    V[@"card"] = self.cards[self.cardIndex][self.flipped];
    V[@"cardCount"] = [NSString stringWithFormat:@"%d/%d", self.correct, self.attempts];
    for (NSView *s in self.row.subviews)
      if ([s isKindOfClass:NSSlider.class] && !NSEvent.pressedMouseButtons) {
        if (s.tag == 201) {
          if ([s.identifier isEqual:@"seek"] && self.trackLength) {
            double len = self.trackLength / MAX(1, self.mediaZoom),
                   start =
                       MAX(0, MIN(self.trackLength - len, [self.runtime[@"center"] doubleValue] - len / 2));
            [(NSSlider *)s setDoubleValue:(CMTimeGetSeconds(self.player.currentTime) - start) / len];
          }
          continue;
        }
        if ([(LevelSlider *)s dragging])
          continue;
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
    if ([on containsObject:@"live11"] || [self.page isEqual:@"Mac"] || [C[@"pins"] containsObject:@"cpu"] ||
        [C[@"pins"] containsObject:@"ram"] || [C[@"pins"] containsObject:@"disk"] ||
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
  if (t - lastAmbient < 1. / MAX(1, NUM("fps")))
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
    if (b.effect && !b.history && !self.reduced) {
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
  if (![self allowedTap:b])
    return;
  if (EQ(@"taskNow") && self.runtime[@"task"]) {
    NSUInteger n = [self.tasks indexOfObject:self.runtime[@"task"]];
    if (n != NSNotFound)
      self.taskIndex = (int)n;
    [self go:@"Checklist"];
    [self report:self.runtime[@"task"][@"text"] title:@"Pinned task"];
    return;
  }
  if (!self.reduced && [C[@"motion"] isEqual:@"Ripple"]) {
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
  if ([k isEqual:@"plus"]) {
    [self plusAction:u];
    return;
  }
  if ([k isEqual:@"utility"]) {
    [self advanced:u];
    return;
  }
  if ([k isEqual:@"recent"]) {
    int r = [v intValue];
    NSString *app = self.recents.count > r ? self.recents[r] : nil;
    if (app)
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
    [self go:v];
    return;
  }
  if ([k isEqual:@"app"] || [k isEqual:@"folder"]) {
    [NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:v.stringByExpandingTildeInPath]];
    return;
  }
  if ([k isEqual:@"url"]) {
    NSURL *link = [NSURL URLWithString:v];
    if ([link.scheme.lowercaseString isEqual:@"https"] && link.host.length)
      [NSWorkspace.sharedWorkspace openURL:link];
    else
      [self flash:@"Invalid URL"];
    return;
  }
  if ([k isEqual:@"media"]) {
    if (self.player && [v intValue] < 3 &&
        (self.player.rate > 0 || [self.runtime[@"localSource"] boolValue])) {
      if ([v intValue] == 1)
        [self mediaActions:@"localPlay"];
      else
        [self seekTo:CMTimeGetSeconds(self.player.currentTime) + ([v intValue] == 0 ? -15 : 15)];
      return;
    }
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
  if (EQ(@"hub") || EQ(@"home")) {
    [self go:EQ(@"home") ? @"Home" : @"hub"];
    return;
  }
  if (EQ(@"back") || EQ(@"next")) {
    NSInteger n = [self.page isEqual:@"hub"] ? [PAGES count] : [PAGES[self.page] count],
              m = [self.page isEqual:@"Home"] ? 16 : [C[@"limit"] intValue];
    self.offset += EQ(@"next") ? m : -m;
    if (self.offset < 0)
      self.offset = ((n - 1) / m) * m;
    [self render];
    return;
  }
  if (EQ(@"edit")) {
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
    storeConfig(d);
    [self render];
    return;
  }
  if (EQ(@"clock") || EQ(@"date") || EQ(@"persian"))
    [self go:@"Calendar"];
  if (EQ(@"battery"))
    [self go:@"Mac"];
  if (EQ(@"cpu") || EQ(@"ram") || EQ(@"disk") || EQ(@"uptime"))
    [NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:A[@"a13"][@"value"]]];
  if (EQ(@"start") || EQ(@"short") || EQ(@"long")) {
    self.started = now();
    [self.intervals removeAllObjects];
    self.deadline = self.started + 60 * (EQ(@"start") ? [C[@"focus"] intValue] : EQ(@"short") ? 5 : 15);
  }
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
    [self.intervals removeAllObjects];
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
  NSArray *excluded = [PREF[@"exclude"] componentsSeparatedByString:@","];
  for (NSString *item in self.recents.copy) {
    NSBundle *b = [NSBundle bundleWithPath:item];
    if ([excluded containsObject:b.bundleIdentifier ?: @""] ||
        [excluded containsObject:item.lastPathComponent.stringByDeletingPathExtension])
      [self.recents removeObject:item];
  }
  if (app.bundleURL.path && ![excluded containsObject:app.bundleIdentifier ?: @""] &&
      ![excluded containsObject:app.localizedName ?: @""] &&
      app.activationPolicy == NSApplicationActivationPolicyRegular) {
    [self.recents removeObject:app.bundleURL.path];
    [self.recents insertObject:app.bundleURL.path atIndex:0];
    if (self.recents.count > 4)
      [self.recents removeLastObject];
  }
  self.front = NSWorkspace.sharedWorkspace.frontmostApplication.bundleIdentifier ?: @"";
  if (!self.safeMode && [C[@"auto"] boolValue] && ![self.front isEqual:NSBundle.mainBundle.bundleIdentifier])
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
  NSDictionary *saved = load(@"settings.json");
  self.cfg = upgrade(load(@"default.json"), saved);
  self.runtime = [NSMutableDictionary dictionary];
  self.timers = [NSMutableArray array];
  self.intervals = [NSMutableArray array];
  self.scale = 25;
  self.mediaZoom = 1;
  self.safeMode = [NSProcessInfo.processInfo.arguments containsObject:@"--safe"];
  [NSNotificationCenter.defaultCenter addObserver:self
                                         selector:@selector(displayChanged:)
                                             name:NSApplicationDidChangeScreenParametersNotification
                                           object:nil];
  if (!self.cfg) {
    [NSApp terminate:nil];
    return;
  }
  self.values = [NSMutableDictionary dictionary];
  self.remaining = [C[@"focus"] intValue] * 60;
  self.row = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 994, 30)];
  self.row.wantsLayer = YES;
  [self.row.widthAnchor constraintEqualToConstant:994].active = YES;
  [self.row.heightAnchor constraintEqualToConstant:30].active = YES;
  self.row.appearance = [NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
  [self go:self.safeMode ? @"Home" : C[@"startup"] ?: @"Home"];
  [self activated:nil];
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
