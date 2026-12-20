- (void)saveDesk {
  NSMutableArray *slots = [NSMutableArray array];
  for (id w in allWindows()) {
    CGRect f = rbRect(w);
    if (!CGRectIsEmpty(f))
      [slots addObject:@[ w, [NSValue valueWithRect:f] ]];
  }
  R[@"desk"] = slots;
}
- (void)tilePair:(NSArray *)wins ratio:(double)x {
  if (wins.count < 2) {
    [self flash:@"Need 2 windows"];
    return;
  }
  NSRect f = NSScreen.screens.firstObject.visibleFrame;
  f.origin.y = NSScreen.screens.firstObject.frame.size.height - NSMaxY(f);
  NSRect a, b;
  NSDivideRect(f, &a, &b, f.size.width * MAX(.2, MIN(.8, x)), NSMinXEdge);
  BOOL ok = rbPlace(wins[0], a);
  if (!rbPlace(wins[1], b) || !ok)
    [self flash:@"Cannot resize"];
}
- (void)windowsPanel {
  if (!AXIsProcessTrusted()) {
    [self message:@"Enable Accessibility for RibbonBar in System Settings, then reopen Windows."];
    return;
  }
  NSArray *front = rbWindows(NSWorkspace.sharedWorkspace.frontmostApplication);
  NSMutableArray *wins = [front mutableCopy];
  for (id w in allWindows())
    if (![wins containsObject:w])
      [wins addObject:w];
  RBWeak;
  [self strip:@"Windows"
        items:@[
          @"Map", @"Arrange",
          @{@"t" : @"Split ↔",
            @"drag" : @YES,
            @"w" : @1.8},
          @"Save", @"Restore",
          @{@"t" : @"Hold to peek",
            @"drag" : @YES},
          @"Pair"
        ]
      handler:^(NSInteger i, double x, NSInteger phase) {
        RBStrong;
        if (i == 0) {
          [s windowMap:front start:0];
        }
        if (i == 1) {
          [s arrange:wins];
        }
        if (i == 2 && phase != 3)
          [s tilePair:wins ratio:x];
        if (i == 3) {
          [s saveDesk];
          [s flash:@"Desk saved"];
        }
        if (i == 4) {
          NSArray *desk = s.runtime[@"desk"];
          int n = 0;
          for (NSArray *slot in desk)
            n += rbPlace(slot[0], [slot[1] rectValue]);
          [s flash:[NSString stringWithFormat:@"Restored %d", n]];
        }
        if (i == 5 && wins.count > 1) {
          if (!phase) {
            rbRaise(wins[1]);
            s.onExit = ^{
              rbRaise(wins.firstObject);
            };
          }
          if (phase >= 2) {
            s.onExit = nil;
            rbRaise(wins.firstObject);
          }
        }
        if (i == 6)
          [s launchPair];
      }];
}
- (void)launchPair {
  NSMutableArray *apps = [NSMutableArray array];
  for (NSString *key in @[ @"leftApp", @"rightApp" ]) {
    NSURL *url = [NSWorkspace.sharedWorkspace URLForApplicationWithBundleIdentifier:OPTIONS[key]];
    if (!url) {
      [self message:@"Choose two installed application bundle IDs in Studio → Behavior."];
      return;
    }
    [apps addObject:url];
  }
  if ([apps[0] isEqual:apps[1]]) {
    [self message:@"Choose two different applications."];
    return;
  }
  for (NSURL *url in apps)
    [NSWorkspace.sharedWorkspace openURL:url];
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 1600 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
    NSMutableArray *wins = [NSMutableArray array];
    for (NSURL *url in apps) {
      id w =
          rbWindows([NSRunningApplication
                        runningApplicationsWithBundleIdentifier:[NSBundle bundleWithURL:url].bundleIdentifier]
                        .firstObject)
              .firstObject;
      if (w)
        [wins addObject:w];
    }
    [self tilePair:wins ratio:[OPTIONS[@"split"] doubleValue] / 100];
  });
}
- (void)windowMap:(NSArray *)wins start:(NSUInteger)start {
  if (!wins.count) {
    [self message:@"No standard windows in the front app."];
    return;
  }
  NSMutableArray *items = [NSMutableArray array];
  for (NSUInteger i = start; i < MIN(start + 6, wins.count); i++)
    [items addObject:@{
      @"image" : windowMap(rbRect(wins[i])),
      @"alt" : [NSString stringWithFormat:@"Window %lu", i + 1]
    }];
  if (wins.count > 6)
    [items addObject:@"More"];
  RBWeak;
  [self strip:@"Windows"
        items:items
      handler:^(NSInteger i, double x, NSInteger p) {
        RBStrong;
        if ([items[i] isKindOfClass:NSString.class])
          [s windowMap:wins start:start + 6 >= wins.count ? 0 : start + 6];
        else {
          rbRaise(wins[start + i]);
          [s baseStrip];
        }
      }];
}
- (void)arrange:(NSArray *)wins {
  if (!wins.count) {
    [self message:@"No adjustable windows."];
    return;
  }
  RBWeak;
  [self strip:@"Windows"
        items:@[ @"Left", @"Right", @"Center", @"Fill", @"Minimize", @"Swap pair", @"Next display" ]
      handler:^(NSInteger i, double x, NSInteger p) {
        RBStrong;
        id w = wins.firstObject;
        NSRect f = NSScreen.screens.firstObject.visibleFrame, old = rbRect(w);
        CGFloat height = NSScreen.screens.firstObject.frame.size.height;
        f.origin.y = height - NSMaxY(f);
        if (i < 2) {
          f.size.width /= 2;
          f.origin.x += i * f.size.width;
        }
        if (i == 2)
          f = NSMakeRect(NSMidX(f) - old.size.width / 2, NSMidY(f) - old.size.height / 2, old.size.width,
                         old.size.height);
        if (i == 4) {
          AXUIElementSetAttributeValue((__bridge AXUIElementRef)w, kAXMinimizedAttribute, kCFBooleanTrue);
          return;
        }
        if (i == 5) {
          if (wins.count >= 2)
            [s tilePair:@[ wins[1], wins[0] ] ratio:.5];
          return;
        }
        if (i == 6) {
          NSArray *screens = NSScreen.screens;
          if (screens.count < 2) {
            [s flash:@"One display"];
            return;
          }
          NSInteger n = 0;
          for (NSScreen *screen in screens)
            if (NSPointInRect(NSMakePoint(NSMidX(old), height - NSMidY(old)), screen.frame))
              n = [screens indexOfObject:screen];
          f = [screens[(n + 1) % screens.count] visibleFrame];
          f.origin.y = height - NSMaxY(f);
        }
        if (!rbPlace(w, f))
          [s flash:@"Cannot resize"];
      }];
}
- (void)mixPanel {
  NSInteger music = scriptVolume(@"Music", -1), spotify = scriptVolume(@"Spotify", -1);
  if (music < 0 || spotify < 0) {
    [self message:@"Open Music and Spotify and allow Automation for both to crossfade."];
    return;
  }
  RBWeak;
  [self strip:@"Sound"
        items:@[
          @"Music",
          @{@"t" : @"Music     ↔     Spotify",
            @"w" : @5,
            @"drag" : @YES},
          @"Spotify", @"Restore"
        ]
      handler:^(NSInteger i, double x, NSInteger p) {
        RBStrong;
        if (i == 3 || p == 3) {
          scriptVolume(@"Music", music);
          scriptVolume(@"Spotify", spotify);
          return;
        }
        if (i == 0)
          x = 0;
        if (i == 2)
          x = 1;
        if (p == 1 && now() - [s.runtime[@"mixTime"] doubleValue] < .08)
          return;
        s.runtime[@"mixTime"] = @(now());
        double ceiling = [s.cfg[@"smart"][@"mixMax"] doubleValue];
        scriptVolume(@"Music", lround(ceiling * cos(x * M_PI_2)));
        scriptVolume(@"Spotify", lround(ceiling * sin(x * M_PI_2)));
      }];
}
- (void)talkPanel {
  if (![self.front isEqual:@"us.zoom.xos"] || !AXIsProcessTrusted()) {
    [self message:@"Open a Zoom meeting. Enable Zoom’s hold-Space push to talk and allow Accessibility."];
    return;
  }
  NSRunningApplication *zoom = NSWorkspace.sharedWorkspace.frontmostApplication;
  id app = CFBridgingRelease(AXUIElementCreateApplication(zoom.processIdentifier));
  id meeting = rbAttr(app, @"AXFocusedWindow");
  NSString *title = rbAttr(meeting, @"AXTitle");
  if (![title localizedCaseInsensitiveContainsString:@"meeting"]) {
    [self message:@"Focus the Zoom Meeting window before using push to talk."];
    return;
  }
  RBWeak;
  [self strip:@"Sound"
        items:@[
          @{@"t" : @"Zoom    ·    Hold to talk while muted",
            @"drag" : @YES}
        ]
      handler:^(NSInteger i, double x, NSInteger phase) {
        RBStrong;
        if (!phase && zoom.active && !s.onExit && [meeting isEqual:rbAttr(app, @"AXFocusedWindow")]) {
          NSString *role = rbAttr(rbAttr(app, @"AXFocusedUIElement"), @"AXRole");
          if ([role isEqual:@"AXTextArea"] || [role isEqual:@"AXTextField"]) {
            [s flash:@"Leave chat first"];
            return;
          }
          void (^space)(BOOL) = ^(BOOL down) {
            CGEventRef e = CGEventCreateKeyboardEvent(NULL, 49, down);
            CGEventPostToPid(zoom.processIdentifier, e);
            CFRelease(e);
          };
          space(YES);
          s.onExit = ^{
            space(NO);
            [owner.runtime removeObjectForKey:@"talkGuard"];
          };
          id guardToken = [NSObject new];
          s.runtime[@"talkGuard"] = guardToken;
          dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 30 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
            if (s.runtime[@"talkGuard"] == guardToken && s.onExit &&
                [s.runtime[@"surface"] isEqual:@"Sound"]) {
              s.onExit();
              s.onExit = nil;
            }
          });
        } else if (phase >= 2 && s.onExit) {
          s.onExit();
          s.onExit = nil;
        }
      }];
}
// The waiting pad belongs to one particular request. A new row, including a second
// request with the same title, makes any earlier completion harmless.
- (RBPad *)beginMicRequest {
  if (!self.visible || self.resting || self.lockUntil || R[@"privateMode"] || R[@"recoveryMode"] ||
      R[@"activeTouch"] || R[@"frozen"])
    return nil;
  RBWeak;
  [self strip:@"Mic permission"
        items:@[ @"Opening microphone meter · Cancel" ]
      handler:^(NSInteger i, double x, NSInteger phase) {
        if (phase == 2)
          [owner baseStrip];
      }];
  if (![R[@"surface"] isEqual:@"Mic permission"] || self.row.subviews.count != 2)
    return nil;
  return (RBPad *)self.row.subviews.lastObject;
}
- (BOOL)micRequestActive:(RBPad *)request {
  return request && request.superview == self.row && !request.hidden && self.visible && !self.resting &&
         !self.lockUntil && !R[@"privateMode"] && !R[@"recoveryMode"] && !R[@"activeTouch"] &&
         !R[@"frozen"] && [R[@"surface"] isEqual:@"Mic permission"];
}
- (void)micPanel {
  RBPad *request = [self beginMicRequest];
  if (!request)
    return;
  RBWeak;
  [AVCaptureDevice
      requestAccessForMediaType:AVMediaTypeAudio
              completionHandler:^(BOOL granted) {
                dispatch_async(dispatch_get_main_queue(), ^{
                  RBStrong;
                  if (![s micRequestActive:request])
                    return;
                  if (!granted) {
                    [s message:@"Microphone access is off. Enable it in System Settings to use the meter."];
                    return;
                  }
                  [s endTransient];
                  AVAudioEngine *meter = [AVAudioEngine new];
                  AVAudioInputNode *input = meter.inputNode;
                  AVAudioFormat *fmt = [input outputFormatForBus:0];
                  if (!fmt.channelCount || !fmt.sampleRate) {
                    [s message:@"No microphone input"];
                    return;
                  }
                  __block float peak = 0;
                  __block double last = 0;
                  [s strip:@"Sound"
                        items:@[ @"● Mic active", @"Level", @"Clear peak", @"Stop" ]
                      handler:^(NSInteger i, double x, NSInteger p) {
                        if (i == 2)
                          peak = 0;
                        if (i == 3)
                          [owner baseStrip];
                      }];
                  if (![s.runtime[@"surface"] isEqual:@"Sound"] || s.row.subviews.count != 5 ||
                      ![s.row.subviews[2] isKindOfClass:RBPad.class])
                    return;
                  RBPad *label = s.row.subviews[2];
                  [input installTapOnBus:0
                              bufferSize:2048
                                  format:fmt
                                   block:^(AVAudioPCMBuffer *buf, AVAudioTime *t) {
                                     if (!buf.floatChannelData || now() - last < .08)
                                       return;
                                     last = now();
                                     float v = 0;
                                     for (unsigned i = 0; i < buf.frameLength; i++)
                                       v = fmaxf(v, fabsf(buf.floatChannelData[0][i]));
                                     dispatch_async(dispatch_get_main_queue(), ^{
                                       peak = MAX(peak, v);
                                       label.marker = MIN(1, sqrt(v));
                                       label.caption =
                                           [NSString stringWithFormat:@"%.0f dB   Peak %.0f",
                                                                      20 * log10(MAX(.00001, v)),
                                                                      20 * log10(MAX(.00001, peak))];
                                       label.needsDisplay = YES;
                                     });
                                   }];
                  NSError *err = nil;
                  if (![meter startAndReturnError:&err]) {
                    [input removeTapOnBus:0];
                    [s message:@"Could not start the input meter"];
                    return;
                  }
                  s.onExit = ^{
                    [input removeTapOnBus:0];
                    [meter stop];
                  };
                  dispatch_after(
                      dispatch_time(DISPATCH_TIME_NOW, [s.cfg[@"smart"][@"micTime"] intValue] * NSEC_PER_SEC),
                      dispatch_get_main_queue(), ^{
                        if (meter.running)
                          [owner baseStrip];
                      });
                });
              }];
}
