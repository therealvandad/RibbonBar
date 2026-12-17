- (void)success {
  [self flash:@"✓"];
  if (self.reduced)
    return;
  CABasicAnimation *a = [CABasicAnimation animationWithKeyPath:@"opacity"];
  a.fromValue = @.66;
  a.toValue = @1;
  a.duration = .22;
  [self.row.layer addAnimation:a forKey:@"success"];
}
- (void)startTools {
  [self openSection:@"Start"];
}
- (void)openSection:(NSString *)name {
  if (!self.studio || (!self.runtime[@"webReady"] && self.web.loading)) {
    self.runtime[@"section"] = name;
    [self studioOpen];
    return;
  }
  [self studioOpen];
  [self.web callAsyncJavaScript:@"openTools(section)"
                      arguments:@{@"section" : name}
                        inFrame:nil
                 inContentWorld:WKContentWorld.pageWorld
              completionHandler:nil];
}
- (void)rangeChanged:(NSSlider *)s {
  NSString *u = s.identifier;
  double v = s.doubleValue;
  if (EQ(@"minute")) {
    self.scale = 1 + round(v * 119);
    [self flash:[NSString stringWithFormat:@"%.0f min", self.scale]];
  }
  if (EQ(@"zoneSlide"))
    self.zoneOffset = round((v - .5) * 96) * 900;
  if (EQ(@"folderSlide")) {
    NSArray *a = [DB arrayForKey:@"dirs"];
    if (!a.count)
      return;
    NSInteger i = round((a.count - 1) * v);
    self.runtime[@"favorite"] = @(i);
    V[@"openFavorite"] =
        OPT("hideTitles") ? [NSString stringWithFormat:@"Folder %ld", i + 1] : [a[i] lastPathComponent];
  }
  if (EQ(@"seek")) {
    double len = self.trackLength / MAX(1, self.mediaZoom),
           start = MAX(0, MIN(self.trackLength - len, [self.runtime[@"center"] doubleValue] - len / 2));
    [self seekTo:start + v * len];
  }
  if (EQ(@"edgeA"))
    self.mediaA = MIN(self.trackLength * v, MAX(0, self.mediaB - .2));
  if (EQ(@"edgeB"))
    self.mediaB = MAX(self.mediaA + .2, self.trackLength * v);
  self.lastTick = 0;
}
- (void)addRange:(NSString *)u frame:(NSRect)f {
  NSSlider *s = [NSSlider sliderWithValue:0
                                 minValue:0
                                 maxValue:1
                                   target:self
                                   action:@selector(rangeChanged:)];
  s.identifier = u;
  s.continuous = YES;
  s.tag = 201;
  s.frame = f;
  s.accessibilityLabel = A[u][@"label"];
  s.doubleValue = EQ(@"minute")      ? (self.scale - 1) / 119
                  : EQ(@"zoneSlide") ? .5 + self.zoneOffset / 86400
                  : EQ(@"edgeB")     ? self.mediaB / MAX(1, self.trackLength)
                  : EQ(@"edgeA")     ? self.mediaA / MAX(1, self.trackLength)
                                     : 0;
  [self.row addSubview:s];
}
- (void)refreshMirror {
  if (!self.mirror.visible || !self.row.window)
    return;
  NSBitmapImageRep *rep = [self.row bitmapImageRepForCachingDisplayInRect:self.row.bounds];
  if (!rep)
    return;
  [self.row cacheDisplayInRect:self.row.bounds toBitmapImageRep:rep];
  NSImage *i = [[NSImage alloc] initWithSize:self.row.bounds.size];
  [i addRepresentation:rep];
  self.livePreview.image = i;
}
- (void)keyboardTap:(NSButton *)sender {
  if (sender.tag >= self.row.subviews.count)
    return;
  NSView *view = self.row.subviews[sender.tag];
  if ([view isKindOfClass:Tile.class]) {
    Tile *b = (Tile *)view;
    if ([self needsHold:b.uid]) {
      if (![self approve:@"Confirm protected action" text:A[b.uid][@"label"] button:@"Continue"])
        return;
      self.runtime[@"held"] = b.uid;
      self.runtime[@"heldTime"] = @(now());
    }
    if (![A[b.uid][@"kind"] isEqual:@"key"])
      [b performClick:nil];
    else {
      [self.mirror orderOut:nil];
      [self.runtime[@"previous"] activateWithOptions:0];
      dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 300 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
        [b performClick:nil];
      });
    }
  } else if ([view isKindOfClass:NSSlider.class]) {
    NSSlider *s = (NSSlider *)view;
    s.doubleValue = [(NSSlider *)sender doubleValue];
    [s sendAction:s.action to:s.target];
  }
}
- (void)keyboardRowUpdate {
  if (!self.mirror)
    return;
  for (NSView *v in self.keyboardRow.subviews.copy)
    [v removeFromSuperview];
  int i = 0;
  for (NSView *v in self.row.subviews) {
    NSControl *control = nil;
    if ([v isKindOfClass:Tile.class]) {
      Tile *b = (Tile *)v;
      control = [NSButton buttonWithTitle:A[b.uid][@"label"] ?: b.uid
                                   target:self
                                   action:@selector(keyboardTap:)];
      control.enabled = b.enabled;
    }
    if ([v isKindOfClass:NSSlider.class]) {
      NSSlider *s = (NSSlider *)v;
      control = [NSSlider sliderWithValue:s.doubleValue
                                 minValue:s.minValue
                                 maxValue:s.maxValue
                                   target:self
                                   action:@selector(keyboardTap:)];
      control.accessibilityLabel = s.accessibilityLabel;
    }
    if (control) {
      control.tag = i;
      [self.keyboardRow addArrangedSubview:control];
    }
    i++;
  }
  [self.mirror recalculateKeyViewLoop];
  [self.mirror makeFirstResponder:self.keyboardRow.subviews.firstObject];
  [self refreshMirror];
}
- (void)mirrorOpen {
  NSRunningApplication *front = NSWorkspace.sharedWorkspace.frontmostApplication;
  if (front && front != NSRunningApplication.currentApplication)
    self.runtime[@"previous"] = front;
  if (!self.mirror) {
    CGFloat w = MIN(1840, NSScreen.mainScreen.visibleFrame.size.width - 20);
    self.mirror = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, w, 135)
                                              styleMask:15
                                                backing:2
                                                  defer:NO];
    self.mirror.releasedWhenClosed = NO;
    self.mirror.title = @"RibbonBar • Tab to navigate, Space to activate, arrows to adjust";
    self.livePreview = [[NSImageView alloc] initWithFrame:NSMakeRect(10, 55, w - 20, 76)];
    self.livePreview.imageScaling = NSImageScaleAxesIndependently;
    self.livePreview.autoresizingMask = NSViewWidthSizable;
    self.keyboardRow = [[NSStackView alloc] initWithFrame:NSMakeRect(6, 5, w - 12, 44)];
    self.keyboardRow.orientation = NSUserInterfaceLayoutOrientationHorizontal;
    self.keyboardRow.distribution = NSStackViewDistributionFillEqually;
    self.keyboardRow.autoresizingMask = NSViewWidthSizable;
    [self.mirror.contentView addSubview:self.livePreview];
    [self.mirror.contentView addSubview:self.keyboardRow];
    [self.mirror center];
  }
  [NSApp activateIgnoringOtherApps:YES];
  [self.mirror makeKeyAndOrderFront:nil];
  [self keyboardRowUpdate];
}
- (void)backupRestore:(NSString *)u {
  NSDictionary *saved = load([NSString stringWithFormat:@"saved%@.json", [u substringFromIndex:7]]);
  if (!saved) {
    [self flash:@"No copy yet"];
    return;
  }
  if (![self approve:@"Restore saved layout?"
                text:@"Your current settings will move to the first recovery slot."
              button:@"Restore"])
    return;
  NSDictionary *cfg = upgrade(load(@"default.json"), saved);
  if (!storeConfig(cfg))
    return;
  self.cfg = cfg;
  [self go:@"Home"];
  [self.web reload];
}
- (void)statusReport:(BOOL)export {
  NSString *info = [NSString
      stringWithFormat:
          @"RibbonBar %@ • macOS %@\nServer %@ • Control Strip %@ • visible %@\nLast observed reconnect "
          @"%@\nDesigns %lu • Pages %lu\nIf the strip stays dark, try Reconnect. Shut down and restart if "
          @"macOS cannot detect it. Repeated failures may require Apple Diagnostics.",
          NSBundle.mainBundle.infoDictionary[@"CFBundleShortVersionString"],
          NSProcessInfo.processInfo.operatingSystemVersionString, self.serverPID ? @"up" : @"down",
          self.stripPID ? @"up" : @"down", self.bar.visible ? @"yes" : @"no",
          [DB stringForKey:@"connected"] ?: @"not observed", [C[@"looks"] count], [PAGES count]];
  if (!export) {
    [self report:info title:@"Touch Bar status"];
    return;
  }
  if ([self approve:@"Review diagnostic text • no files or names" text:info button:@"Save locally…"]) {
    NSSavePanel *panel = NSSavePanel.savePanel;
    panel.nameFieldStringValue = @"RibbonBar report.txt";
    if ([panel runModal] == NSModalResponseOK)
      [info writeToURL:panel.URL atomically:YES encoding:4 error:nil];
  }
}
- (void)safeStart {
  self.safeMode = YES;
  [self stopAll];
  [self go:@"Home"];
}
- (void)stopAll {
  self.generation++;
  self.pausedAutomation = YES;
  [self.intervals removeAllObjects];
  [self flash:@"Automation paused"];
}
- (void)macro:(BOOL)start {
  NSArray *steps = C[@"macro"] ?: @[];
  if (!steps.count) {
    [self openSection:@"Privacy"];
    return;
  }
  NSMutableArray *list = [NSMutableArray array];
  for (NSString *k in steps) {
    NSDictionary *a = A[k];
    if (![@[ @"page", @"app", @"folder", @"media" ] containsObject:a[@"kind"]]) {
      [self flash:@"Unsupported step"];
      return;
    }
    [list addObject:[NSString stringWithFormat:@"%lu. %@ • %@", list.count + 1, a[@"label"], a[@"value"]]];
  }
  NSString *summary = [list componentsJoinedByString:@"\n"];
  if (!start) {
    [self report:summary title:@"Sequence preview"];
    return;
  }
  if (![self approve:@"Run these steps?" text:summary button:@"Run"])
    return;
  self.pausedAutomation = NO;
  NSInteger token = ++self.generation;
  int i = 0;
  for (NSString *k in steps) {
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (++i) * 2 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
      if (self.generation != token)
        return;
      Tile *b = [Tile new];
      b.uid = k;
      [self hit:b];
    });
  }
}
- (void)plusAction:(NSString *)u {
  if (EQ(@"source")) {
    self.runtime[@"localSource"] = @NO;
    [self.player pause];
    [self flash:@"System media"];
    return;
  }
  if (EQ(@"welcome"))
    [self openSection:@"Start"];
  else if (EQ(@"starter") || EQ(@"large")) {
    self.runtime[@"layout"] =
        EQ(@"starter") ? @[ @"m1", @"volume", @"clock" ] : @[ @"m5", @"volume", @"brightness", @"clock" ];
    [self go:@"Home"];
  } else if (EQ(@"safe"))
    [self safeStart];
  else if (EQ(@"mirror"))
    [self mirrorOpen];
  else if (EQ(@"tapTest")) {
    self.testIndex = 1;
    [self go:@"Test strip"];
    [self flash:@"Tap 1 through 7"];
  } else if ([u hasPrefix:@"test"]) {
    if ([[u substringFromIndex:4] intValue] == self.testIndex)
      self.testIndex++;
    if (self.testIndex == 8) {
      [self go:@"Start"];
      [self flash:@"✓ All 7 zones"];
    } else
      [self flash:[NSString stringWithFormat:@"Tap %ld", self.testIndex]];
  } else if ([PAGES[@"Devices"] containsObject:u] || [u hasPrefix:@"device"] || [u hasPrefix:@"screen"])
    [self deviceActions:u];
  else if ([PAGES[@"Schedule"] containsObject:u] || [u hasPrefix:@"queue"] || [u hasPrefix:@"zone"])
    [self scheduleActions:u];
  else if ([PAGES[@"File tools"] containsObject:u] || EQ(@"openFavorite"))
    [self fileActions:u];
  else if ([PAGES[@"Playback"] containsObject:u])
    [self mediaActions:u];
  else if ([PAGES[@"Create"] containsObject:u])
    [self colorActions:u];
  else if (EQ(@"quote") || EQ(@"countWords") || EQ(@"regional"))
    [self flash:readSelection(EQ(@"regional")
                                  ? [NSDateFormatter localizedStringFromDate:NSDate.date
                                                                   dateStyle:NSDateFormatterMediumStyle
                                                                   timeStyle:NSDateFormatterNoStyle]
                                  : nil,
                              EQ(@"quote"))];
  else if (EQ(@"language") || EQ(@"switchInput"))
    [self flash:inputLanguage(EQ(@"switchInput"))];
  else if (EQ(@"plain"))
    [self report:[NSPasteboard.generalPasteboard stringForType:NSPasteboardTypeString] ?: @"No text"
           title:@"Plain text preview"];
  else if ([u hasPrefix:@"restore"])
    [self backupRestore:u];
  else if (EQ(@"privacy"))
    [self openSection:@"Privacy"];
  else if (EQ(@"mask")) {
    self.masked = !self.masked;
    [self render];
  } else if (EQ(@"stopRun")) {
    if (self.pausedAutomation) {
      self.pausedAutomation = NO;
      [self flash:@"Automation resumed"];
    } else
      [self stopAll];
  } else if (EQ(@"doRun") || EQ(@"showRun"))
    [self macro:EQ(@"doRun")];
  else if (EQ(@"exportLog") || EQ(@"recoveryLog"))
    [self statusReport:EQ(@"exportLog")];
}
- (void)holdAction:(NSPressGestureRecognizer *)g {
  if (g.state != NSGestureRecognizerStateBegan)
    return;
  Tile *b = (Tile *)g.view;
  self.awaiting = nil;
  self.runtime[@"held"] = b.uid;
  self.runtime[@"heldTime"] = @(now());
  if (![self needsHold:b.uid] && ([b.uid isEqual:@"m5"] || [b.uid isEqual:@"m6"] || [b.uid isEqual:@"m7"] ||
                                  [b.uid isEqual:@"m3"] || [b.uid isEqual:@"m4"])) {
    NSString *old = self.page;
    [self go:@"Sliders"];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 6 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
      if ([self.page isEqual:@"Sliders"])
        [self go:old];
    });
  } else
    [self hit:b];
}
- (BOOL)allowedTap:(Tile *)b {
  NSString *u = b.uid;
  NSDictionary *a = A[u];
  BOOL held = [self.runtime[@"held"] isEqual:u] && now() - [self.runtime[@"heldTime"] doubleValue] < .8;
  if (held)
    [self.runtime removeObjectForKey:@"held"];
  if (!held && [self needsHold:u]) {
    [self flash:@"Hold to activate"];
    return NO;
  }
  if (!held && [self.lastControl isEqual:u] && now() - self.stamp < NUM("repeat"))
    return NO;
  self.lastControl = u;
  self.stamp = now();
  if ((OPT("speak") || OPT("second")) && !held &&
      (![self.awaiting isEqual:u] || now() - self.confirmedAt > 4)) {
    self.awaiting = u;
    self.confirmedAt = now();
    [self flash:[@"Again • " stringByAppendingString:a[@"label"]]];
    if (OPT("speak")) {
      if (!self.speech)
        self.speech = [AVSpeechSynthesizer new];
      [self.speech speakUtterance:[AVSpeechUtterance speechUtteranceWithString:a[@"label"]]];
    }
    return NO;
  }
  self.awaiting = nil;
  return YES;
}
- (BOOL)needsHold:(NSString *)u {
  NSDictionary *a = A[u];
  return [a[@"hold"] doubleValue] > 0 ||
         (OPT("holdLaunch") && ([@[ @"url", @"shortcut" ] containsObject:a[@"kind"]] ||
                                [u isEqual:@"joinEvent"] || [u isEqual:@"doRun"]));
}
