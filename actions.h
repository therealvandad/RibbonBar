// The menu stays reachable even when Home is customized or a detector has no permission.
- (void)registerActions {
  NSMenu *menu = [NSMenu new];
  NSMenuItem *entry = [self.status.menu insertItemWithTitle:@"Automations"
                                                     action:nil
                                              keyEquivalent:@""
                                                    atIndex:1];
  entry.submenu = menu;
  for (NSArray *s in @[
         @[ @"AI toolbar", @"aiToolbar" ], @[ @"Summarize selection…", @"aiSelection" ],
         @[ @"Check copied link…", @"linkPreview" ], @[ @"Preview Finder names…", @"finderPreview" ],
         @[ @"Connect Music or Spotify…", @"enablePlayback" ], @[ @"Presentation controls", @"manualSlides" ],
         @[ @"Privacy shield", @"privacySwitch:" ], @[ @"Wider targets", @"toggleWidth:" ],
         @[ @"High contrast and larger labels", @"toggleReading:" ]
       ]) {
    NSMenuItem *item = [menu addItemWithTitle:s[0] action:NSSelectorFromString(s[1]) keyEquivalent:@""];
    item.target = self;
    R[s[1]] = item;
  }
  [self resetClipboardSignal];
  [self applyEnvironment];
}
- (NSInteger)pageSize {
  NSInteger base = MAX(1, [C[@"limit"] integerValue]);
  return R[@"largeType"] || R[@"wide"] ? MIN(5, base) : base;
}
- (void)toggleWidth:(NSMenuItem *)sender {
  if (R[@"wide"])
    [R removeObjectForKey:@"wide"];
  else
    R[@"wide"] = @YES;
  [R removeObjectsForKeys:@[ @"misses", @"offerWide", @"missAt" ]];
  ((NSMenuItem *)R[@"toggleWidth:"]).state = R[@"wide"] ? NSControlStateValueOn : NSControlStateValueOff;
  if (!R[@"surface"]) {
    self.offset = 0;
    [self render];
  }
}
- (void)toggleReading:(NSMenuItem *)sender {
  sender.state = sender.state == NSControlStateValueOn ? NSControlStateValueOff : NSControlStateValueOn;
  [self applyEnvironment];
}
- (void)privacySwitch:(NSMenuItem *)sender {
  sender.state = sender.state == NSControlStateValueOn ? NSControlStateValueOff : NSControlStateValueOn;
  [self applyEnvironment];
}
- (void)missedTarget {
  if (!ON("offerWidth") || R[@"wide"] || self.resting || R[@"privateMode"])
    return;
  NSInteger count = now() - [R[@"missAt"] doubleValue] < 30 ? [R[@"misses"] integerValue] + 1 : 1;
  R[@"misses"] = @(count);
  R[@"missAt"] = @(now());
  if (count >= 3) {
    R[@"offerWide"] = @(now() + 25);
    [self flash:@"Try wider targets"];
  }
}
- (void)applyEnvironment {
  rbFollowLanguage = ON("followLanguage");
  if (self.resting || !self.row || R[@"recoveryMode"])
    return;
  BOOL privacy =
      [R[@"privacySwitch:"] state] == NSControlStateValueOn || (ON("sharingPrivacy") && rbSharing());
  BOOL large = [R[@"toggleReading:"] state] == NSControlStateValueOn || (ON("autoAccess") && rbReadable());
  RBCanvas *canvas = canvasOf(self.row);
  if (large != [R[@"largeType"] boolValue] && ![self busyBar]) {
    if (large)
      R[@"largeType"] = @YES;
    else
      [R removeObjectForKey:@"largeType"];
    canvas.readable = large;
    self.offset = 0;
    if (!R[@"surface"])
      [self render];
    else
      canvas.needsDisplay = YES;
  }
  if (privacy == [R[@"privateMode"] boolValue])
    return;
  [self resetClipboardSignal];
  if (privacy) {
    R[@"privateMode"] = @YES;
    [self resetInteraction];
    [self endTransient];
    [self clearContext];
    [R removeObjectsForKeys:@[
      @"workRow", @"workActive", @"aiReview", @"linkUntil", @"expanded", @"nameCount", @"song",
      @"previewToken"
    ]];
    [self go:@"Home"];
    self.liveStatus.title = @"Privacy shield · previews hidden";
  } else {
    [R removeObjectForKey:@"privateMode"];
    [self go:@"Home"];
  }
  canvas.outgoing = nil;
  canvas.needsDisplay = YES;
}
- (void)clearLinkSignal {
  [R removeObjectsForKeys:@[ @"linkProbe", @"linkUntil", @"linkCheck", @"linkPID" ]];
}
- (void)resetClipboardSignal {
  [self clearLinkSignal];
  self.clipCounter = NSPasteboard.generalPasteboard.changeCount;
  self.clipUntil = 0;
  R[@"observedClipboard"] = @(self.clipCounter);
}
- (BOOL)allowClipboardFor:(pid_t)pid automatic:(BOOL)automatic {
  if (self.resting || self.lockUntil || R[@"privateMode"] || R[@"recoveryMode"] || self.livePaused)
    return NO;
  if (automatic && (!ON("linkPreview") || !ON("adaptive") || !ON("ai")))
    return NO;
  NSRunningApplication *app = NSWorkspace.sharedWorkspace.frontmostApplication;
  return pid > 0 && pid == app.processIdentifier && app.bundleIdentifier.length &&
         ![OPTIONS[@"excludedApps"] containsObject:app.bundleIdentifier] &&
         !(ON("sharingPrivacy") && rbSharing());
}
- (void)observeClipboard:(NSPasteboard *)p pid:(pid_t)pid {
  NSInteger version = p.changeCount;
  if ([R[@"observedClipboard"] integerValue] == version)
    return;
  [self clearLinkSignal];
  R[@"observedClipboard"] = @(version);
  if (![self allowClipboardFor:pid automatic:YES] || !rbLinkCurrent(p, version))
    return;
  NSObject *token = [NSObject new];
  R[@"linkProbe"] = token;
  NSDictionary *settings = C;
  double until = now() + 14;
  RBWeak;
  // A match is metadata only. Ask, Default and Always Deny wait for a deliberate tap.
  void (^offer)(void) = ^{
    RBStrong;
    if (s.runtime[@"linkProbe"] != token || s.cfg != settings || now() >= until ||
        ![s allowClipboardFor:pid automatic:YES] || !rbLinkCurrent(p, version))
      return;
    BOOL check = rbLinkNeedsTap(p);
    if (!check && !rbLinkAtVersion(p, version, YES))
      return;
    if (s.runtime[@"linkProbe"] != token || s.cfg != settings || now() >= until ||
        ![s allowClipboardFor:pid automatic:YES] || !rbLinkCurrent(p, version))
      return;
    s.runtime[@"linkCheck"] = @(check);
    s.runtime[@"linkPID"] = @(pid);
    s.runtime[@"linkUntil"] = @(until);
  };
  if (@available(macOS 15.4, *)) {
    [p detectPatternsForPatterns:[NSSet setWithObject:NSPasteboardDetectionPatternProbableWebURL]
               completionHandler:^(NSSet *matches, NSError *error) {
                 if (!error && [matches containsObject:NSPasteboardDetectionPatternProbableWebURL])
                   dispatch_async(dispatch_get_main_queue(), offer);
               }];
  } else
    offer();
}
- (void)linkPreview {
  [self previewLink:NSPasteboard.generalPasteboard automatic:NO];
}
- (void)previewLink:(NSPasteboard *)p automatic:(BOOL)automatic {
  pid_t pid = NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier;
  if (![self allowClipboardFor:pid automatic:automatic])
    return;
  NSInteger version = p.changeCount;
  if (automatic && (version != [R[@"observedClipboard"] integerValue] || pid != [R[@"linkPID"] intValue] ||
                    [R[@"linkUntil"] doubleValue] <= now())) {
    [self clearLinkSignal];
    [self updateContext];
    return;
  }
  [self clearLinkSignal];
  NSObject *token = [NSObject new];
  R[@"linkProbe"] = token;
  NSDictionary *preview = rbLinkAtVersion(p, version, NO);
  if (R[@"linkProbe"] != token || ![self allowClipboardFor:pid automatic:automatic] ||
      version != p.changeCount)
    return;
  if (!preview) {
    [self message:@"No accessible link with removable tracking parameters"];
    return;
  }
  NSString *summary = [NSString stringWithFormat:@"%@   ·   Remove %@", preview[@"host"],
                                                 [preview[@"removed"] componentsJoinedByString:@", "]];
  RBWeak;
  [self strip:@"Link preview"
        items:@[
          @{@"t" : summary,
            @"w" : @3},
          @"Copy Clean Link", @"Cancel"
        ]
      handler:^(NSInteger i, double x, NSInteger phase) {
        RBStrong;
        if (s.runtime[@"privateMode"] || phase != 2 || i == 0)
          return;
        if (i == 1) {
          if (s.runtime[@"linkProbe"] != token || ![s allowClipboardFor:pid automatic:automatic] ||
              !rbLinkCurrent(p, version)) {
            [s message:@"Clipboard changed · preview the new link first"];
            return;
          }
          [s copyValue:preview[@"clean"]];
        }
        [s clearLinkSignal];
        [s baseStrip];
      }];
}
- (void)finderPreview {
  if (R[@"privateMode"] || self.resting || self.lockUntil)
    return;
  NSDictionary *error = nil;
  NSString *source = @"tell application \"Finder\"\nset chosen to selection\nset n to count of chosen\nset "
                     @"names to {n}\nrepeat with j from 1 to (minCount(n) of me)\nset end of names to name "
                     @"of (item j of chosen)\nend repeat\nreturn names\nend tell\non minCount(n)\nif n > 100 "
                     @"then return 100\nreturn n\nend minCount";
  NSAppleEventDescriptor *d = [[[NSAppleScript alloc] initWithSource:source] executeAndReturnError:&error];
  if (error || d.numberOfItems < 3) {
    [self message:@"Select two or more items in Finder and allow Automation"];
    return;
  }
  NSMutableArray *names = [NSMutableArray array];
  for (NSInteger j = 2; j <= d.numberOfItems; j++) {
    NSString *n = [d descriptorAtIndex:j].stringValue;
    if (n.length)
      [names addObject:n];
  }
  [self previewNames:names total:[d descriptorAtIndex:1].int32Value page:0];
}
- (void)previewNames:(NSArray *)names total:(NSInteger)total page:(NSInteger)index {
  if (!names.count || index < 0 || index >= names.count || R[@"privateMode"])
    return;
  NSString *sample = [NSString
      stringWithFormat:@"%@   →   %@", shortLabel(names[index], 32), rbNumbered(names[index], index + 1)];
  NSString *position = [NSString stringWithFormat:@"Preview %ld of %ld%@", (long)index + 1, (long)total,
                                                  total > names.count ? @" · first 100" : @""];
  RBWeak;
  [self strip:@"Name preview"
        items:@[ position, @"Previous",
                 @{@"t" : sample,
                   @"w" : @3},
                 @"Next", @"Done" ]
      handler:^(NSInteger i, double x, NSInteger phase) {
        RBStrong;
        if (i == 4) {
          [s baseStrip];
          return;
        }
        if (i == 1 || i == 3)
          [s previewNames:names total:total page:(index + names.count + (i == 1 ? -1 : 1)) % names.count];
      }];
}
- (void)manualSlides {
  if (R[@"deckStarted"]) {
    R[@"hiddenDeck"] = @(NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier);
    [R removeObjectsForKeys:@[ @"manualDeck", @"deckStarted", @"deckPID" ]];
    [self go:@"Home"];
    [self updateContext];
    return;
  }
  [R removeObjectForKey:@"hiddenDeck"];
  if (!AXIsProcessTrusted()) {
    [self requestContext];
    return;
  }
  R[@"manualDeck"] = @(NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier);
  R[@"deckStarted"] = @(now());
  [self go:@"Home"];
  [self updateContext];
}
- (void)enablePlayback {
  NSString *bid = self.front;
  if (!rbMediaApp(bid)) {
    [self message:@"Open Music or Spotify, then choose Connect from the menu"];
    return;
  }
  NSAppleEventDescriptor *app = [NSAppleEventDescriptor descriptorWithBundleIdentifier:bid];
  OSStatus err = AEDeterminePermissionToAutomateTarget(app.aeDesc, typeWildCard, typeWildCard, true);
  [self flash:err ? @"Allow Automation" : @"Player connected"];
  [R removeObjectForKey:@"playerCheck"];
}
- (void)seekPanel {
  NSDictionary *song = R[@"song"];
  if (!song)
    return;
  NSString *bid = self.front;
  double total = [song[@"total"] doubleValue], elapsed = [song[@"time"] doubleValue];
  if (total <= 0 || !rbMediaApp(bid))
    return;
  RBWeak;
  [self strip:@"Scrub"
        items:@[
          @{@"t" : @"Slide to seek",
            @"w" : @6,
            @"x" : @(elapsed / total),
            @"drag" : @YES},
          @"Done"
        ]
      handler:^(NSInteger i, double x, NSInteger phase) {
        RBStrong;
        if (i) {
          [s baseStrip];
          return;
        }
        if ([s.row.subviews count] < 2)
          return;
        RBPad *pad = s.row.subviews[1];
        pad.caption =
            [NSString stringWithFormat:@"%@    ·    −%@", duration(total * x), duration(total * (1 - x))];
        if (phase != 2 || ![s.front isEqual:bid] || s.runtime[@"privateMode"])
          return;
        NSInteger target = MIN((NSInteger)total - 1, MAX(0, (NSInteger)(x * total)));
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
          NSDictionary *current = rbNowPlaying(bid);
          if (!current || fabs([current[@"total"] doubleValue] - total) > .5 ||
              ![NSWorkspace.sharedWorkspace.frontmostApplication.bundleIdentifier isEqual:bid])
            return;
          rbReadScript([NSString stringWithFormat:@"tell application \"%@\" to set player position to %ld",
                                                  rbMediaApp(bid), (long)target]);
        });
      }];
}

// Short-lived signals compete for the two existing Home slots. Screen contents are never sampled.
- (void)pollSignals {
  if (self.resting || R[@"recoveryMode"])
    return;
  [self applyEnvironment];
  if (self.lockUntil)
    return;
  NSRunningApplication *app = NSWorkspace.sharedWorkspace.frontmostApplication;
  NSString *bid = app.bundleIdentifier ?: @"";
  pid_t pid = app.processIdentifier;
  BOOL excluded = [OPTIONS[@"excludedApps"] containsObject:bid] || self.livePaused;
  if (R[@"manualDeck"] && [R[@"manualDeck"] intValue] != pid)
    [R removeObjectsForKeys:@[ @"manualDeck", @"deckStarted" ]];
  if ([R[@"hiddenDeck"] intValue] != pid)
    [R removeObjectForKey:@"hiddenDeck"];
  BOOL deck = !R[@"hiddenDeck"] && ON("presentation") && !excluded &&
              [@[ @"com.apple.iWork.Keynote", @"com.microsoft.Powerpoint", @"org.libreoffice.script" ]
                  containsObject:bid];
  if ((!deck || [R[@"deckPID"] intValue] != pid) && !R[@"manualDeck"])
    [R removeObjectsForKeys:@[ @"deckStarted", @"deckPID" ]];
  if (deck && !R[@"deckProbe"] && !R[@"manualDeck"]) {
    R[@"deckProbe"] = @YES;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
      BOOL active = rbPresenting(pid, bid);
      dispatch_async(dispatch_get_main_queue(), ^{
        [self.runtime removeObjectForKey:@"deckProbe"];
        if (pid != NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier || self.resting ||
            self.runtime[@"manualDeck"] || self.runtime[@"hiddenDeck"])
          return;
        if (active) {
          self.runtime[@"deckPID"] = @(pid);
          if (!self.runtime[@"deckStarted"])
            self.runtime[@"deckStarted"] = @(now());
        } else
          [self.runtime removeObjectsForKeys:@[ @"deckStarted", @"deckPID" ]];
      });
    });
  }
  ((NSMenuItem *)R[@"manualSlides"]).state =
      R[@"deckStarted"] ? NSControlStateValueOn : NSControlStateValueOff;
  if (R[@"privateMode"]) {
    if (![self busyBar])
      [self privateRow];
    return;
  }
  if (excluded || !bid.length) {
    [R removeObjectsForKeys:@[ @"song", @"nameCount", @"linkUntil", @"outputUntil" ]];
    [self resetClipboardSignal];
    return;
  }
  if (ON("linkPreview") && ![R[@"surface"] isEqual:@"Link preview"])
    [self observeClipboard:NSPasteboard.generalPasteboard pid:pid];
  if (ON("outputNotice")) {
    NSString *route = rbOutput();
    if (route && R[@"output"] && ![R[@"output"] isEqual:route])
      R[@"outputUntil"] = @(now() + 8);
    if (route)
      R[@"output"] = route;
  }
  BOOL finder = ON("finderNames") && [bid isEqual:@"com.apple.finder"];
  BOOL player = ON("mediaSeek") && rbMediaApp(bid);
  if (!finder)
    [R removeObjectForKey:@"nameCount"];
  if (!player || ![R[@"playerBid"] isEqual:bid])
    [R removeObjectForKey:@"song"];
  if ((finder || player) && !R[@"signalProbe"] && now() > [R[@"playerCheck"] doubleValue]) {
    R[@"signalProbe"] = @YES;
    R[@"playerCheck"] = @(now() + (finder ? 1 : 2.5));
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
      NSInteger count = finder ? rbSelectionCount(pid) : 0;
      if (finder && count < 2 && rbPermitted(bid))
        count = [rbReadScript(@"tell application \"Finder\" to return count of selection") integerValue];
      NSDictionary *song = player ? rbNowPlaying(bid) : nil;
      dispatch_async(dispatch_get_main_queue(), ^{
        [self.runtime removeObjectForKey:@"signalProbe"];
        if (pid != NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier || self.resting ||
            self.runtime[@"privateMode"])
          return;
        self.runtime[@"nameCount"] = @(count);
        self.runtime[@"song"] = song;
        self.runtime[@"playerBid"] = bid;
        self.runtime[@"songTime"] = @(now());
      });
    });
  }
}
- (void)privateRow {
  if (!R[@"privateMode"] || self.lockUntil)
    return;
  BOOL deck = R[@"deckStarted"] != nil;
  NSString *elapsed = deck ? duration(now() - [R[@"deckStarted"] doubleValue]) : @"";
  NSString *state = deck ? @"Private slides" : @"Private";
  if ([R[@"surface"] isEqual:state] && self.row.subviews.count == 4) {
    if (deck) {
      RBPad *middle = self.row.subviews[2];
      middle.caption = elapsed;
      middle.needsDisplay = YES;
    }
    return;
  }
  RBWeak;
  [self strip:state
        items:deck ? @[ @"Previous", elapsed, @"Next" ] : @[ @"Volume −", @"Privacy shield", @"Volume +" ]
      handler:^(NSInteger i, double x, NSInteger phase) {
        RBStrong;
        if (i == 1 || phase != 2)
          return;
        if (deck)
          [s slideKey:i == 0];
        else {
          NSButton *b = [NSButton new];
          b.tag = i == 0 ? 14 : 13;
          [s tap:b];
        }
      }];
  canvasOf(self.row).outgoing = nil;
}
- (void)slideKey:(BOOL)previous {
  NSRunningApplication *app = NSWorkspace.sharedWorkspace.frontmostApplication;
  if (!app || !R[@"deckStarted"] || [(R[@"manualDeck"] ?: R[@"deckPID"]) intValue] != app.processIdentifier)
    return;
  if (!R[@"manualDeck"] && !rbPresenting(app.processIdentifier, app.bundleIdentifier))
    return;
  [self shortcut:previous ? @"left" : @"right"];
}
- (BOOL)priorityForApp:(NSString *)bid pid:(pid_t)pid role:(NSString *)role {
  if (R[@"privateMode"] || R[@"recoveryMode"] || [role isEqual:@"secure"] || [role isEqual:@"dialog"])
    return NO;
  NSArray *pair = nil;
  double time = now();
  if (R[@"deckStarted"] && [(R[@"manualDeck"] ?: R[@"deckPID"]) intValue] == pid)
    pair = @[ @"special/previous", @"special/next" ];
  else if ([R[@"offerWide"] doubleValue] > time && ON("offerWidth"))
    pair = @[ @"special/wide", @"special/later" ];
  else if ([R[@"outputUntil"] doubleValue] > time && ON("outputNotice"))
    pair = @[ @"special/output", @"special/volume" ];
  else if (ON("focusFinish") && self.deadline > time && self.deadline - time <= 60)
    pair = @[ @"special/countdown", @"special/add" ];
  else if (ON("focusFinish") && [R[@"breakUntil"] doubleValue] > time && !self.deadline)
    pair = @[ @"special/break", @"special/later" ];
  else if (ON("linkPreview") && [R[@"linkUntil"] doubleValue] > time && [R[@"linkPID"] intValue] == pid)
    pair = @[ @"special/link", @"special/later" ];
  else if ([bid isEqual:@"com.apple.finder"] && [R[@"nameCount"] integerValue] > 1 && ON("finderNames"))
    pair = @[ @"special/names", @"special/files" ];
  else if ([R[@"playerBid"] isEqual:bid] && R[@"song"] && ON("mediaSeek"))
    pair = @[ @"special/seek", @"special/sound" ];
  else if (ON("aiToolbar") && ON("ai") && rbAIApp(bid, OPTIONS[@"aiBundles"]))
    pair = @[ @"special/ai", @"special/ask" ];
  if (!pair)
    return NO;
  self.contextID = nil;
  self.liveStatus.title = @"Context controls";
  [self applyPair:pair model:NO];
  for (Tile *b in self.tiles)
    if ([b.recommendation hasPrefix:@"special/"])
      [self paintPriority:b];
  return YES;
}
- (BOOL)paintPriority:(Tile *)b {
  if (![b.recommendation hasPrefix:@"special/"])
    return NO;
  NSString *name = [b.recommendation substringFromIndex:8];
  static NSDictionary *labels;
  static dispatch_once_t once;
  dispatch_once(&once, ^{
    labels = @{
      @"previous" : @[ @"Previous", @"chevron.left" ],
      @"next" : @[ @"Next", @"chevron.right" ],
      @"wide" : @[ @"Wider keys", @"arrow.left.and.right" ],
      @"later" : @[ @"Dismiss", @"xmark" ],
      @"output" : @[ @"Output", @"headphones" ],
      @"volume" : @[ @"Volume", @"speaker.wave.2" ],
      @"countdown" : @[ @"Focus", @"timer" ],
      @"add" : @[ @"+5 min", @"plus.circle" ],
      @"break" : @[ @"5 min break", @"cup.and.saucer" ],
      @"link" : @[ @"Clean link", @"link" ],
      @"names" : @[ @"Names", @"textformat" ],
      @"files" : @[ @"Files", @"folder" ],
      @"seek" : @[ @"Seek", @"slider.horizontal.3" ],
      @"sound" : @[ @"Sound", @"waveform" ],
      @"ai" : @[ @"AI tools", @"sparkles" ],
      @"ask" : @[ @"Ask locally", @"bubble.left" ]
    };
  });
  NSArray *spec = labels[name];
  if (!spec)
    return NO;
  NSString *text = spec.firstObject;
  if ([name isEqual:@"link"] && [R[@"linkCheck"] boolValue])
    text = @"Check link";
  if ([name isEqual:@"next"])
    text = [@"Next  " stringByAppendingString:duration(now() - [R[@"deckStarted"] doubleValue])];
  if ([name isEqual:@"names"])
    text = [NSString stringWithFormat:@"Preview %ld names", (long)[R[@"nameCount"] integerValue]];
  if ([name isEqual:@"countdown"])
    text = duration(ceil(self.deadline - now()));
  if ([name isEqual:@"seek"])
    text = [@"Seek  −" stringByAppendingString:duration([R[@"song"][@"total"] doubleValue] -
                                                        [R[@"song"][@"time"] doubleValue] - now() +
                                                        [R[@"songTime"] doubleValue])];
  if ([name isEqual:@"volume"]) {
    float v = level(NO, NO, 0);
    if (v >= 0)
      text = [NSString stringWithFormat:@"%.0f%%", v * 100];
  }
  if ([name isEqual:@"output"])
    text = shortLabel(R[@"output"] ?: @"Output", 18);
  if ([b.accessibilityLabel isEqual:text] && b.image)
    return YES;
  b.title = [@" " stringByAppendingString:text];
  b.accessibilityLabel = text;
  b.image = [NSImage imageWithSystemSymbolName:spec[1] accessibilityDescription:text];
  b.font = [NSFont systemFontOfSize:12 weight:NSFontWeightMedium];
  b.imagePosition = NSImageLeft;
  b.contentTintColor = rgb(OPTIONS[@"canvasAccent"] ?: @"74EBD4");
  b.needsDisplay = YES;
  return YES;
}
- (BOOL)handlePriority:(Tile *)tile {
  NSString *label = tile.recommendation;
  if (![label hasPrefix:@"special/"])
    return NO;
  if (R[@"privateMode"] || self.resting || self.lockUntil)
    return YES;
  NSString *key = [label substringFromIndex:8];
  if ([key isEqual:@"previous"] || [key isEqual:@"next"])
    [self slideKey:[key isEqual:@"previous"]];
  else if ([key isEqual:@"wide"])
    [self toggleWidth:nil];
  else if ([key isEqual:@"later"]) {
    [R removeObjectsForKeys:@[ @"linkUntil", @"offerWide", @"breakUntil", @"misses" ]];
    [self updateContext];
  } else if ([key isEqual:@"volume"] || [key isEqual:@"output"] || [key isEqual:@"sound"])
    [self go:@"Sound"];
  else if ([key isEqual:@"break"] && [R[@"breakUntil"] doubleValue] > now() && !self.deadline) {
    self.deadline = now() + 300;
    R[@"takingBreak"] = @YES;
    [R removeObjectForKey:@"breakUntil"];
    [self updateContext];
  } else if ([key isEqual:@"countdown"])
    [self go:@"Focus"];
  else if ([key isEqual:@"add"] && self.deadline > now()) {
    self.deadline += 300;
    [self updateContext];
  } else if ([key isEqual:@"link"])
    [self previewLink:NSPasteboard.generalPasteboard automatic:YES];
  else if ([key isEqual:@"names"])
    [self finderPreview];
  else if ([key isEqual:@"files"])
    [self filesPanel];
  else if ([key isEqual:@"seek"])
    [self seekPanel];
  else if ([key isEqual:@"ai"])
    [self aiToolbar];
  else if ([key isEqual:@"ask"])
    [self askMenu];
  return YES;
}
