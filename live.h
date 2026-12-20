- (void)registerLive {
  NSMenu *menu = self.status.menu;
  self.liveStatus = [menu insertItemWithTitle:@"Checking active app…" action:nil keyEquivalent:@"" atIndex:1];
  [menu insertItemWithTitle:@"Enable detailed app context…"
                     action:@selector(requestContext)
              keyEquivalent:@""
                    atIndex:2]
      .target = self;
  [menu insertItemWithTitle:@"Pause or resume suggestions"
                     action:@selector(pauseLive)
              keyEquivalent:@""
                    atIndex:3]
      .target = self;
  NSMenuItem *session = [menu addItemWithTitle:@"Suggestions for this app" action:nil keyEquivalent:@""];
  NSMenu *controls = [[NSMenu alloc] initWithTitle:session.title];
  session.submenu = controls;
  controls.autoenablesItems = NO;
  NSMutableArray *items = [NSMutableArray array];
  for (int slot = 0; slot < 2; slot++) {
    NSMenuItem *item = [controls addItemWithTitle:@"Dismiss suggestion"
                                           action:@selector(dismissControl:)
                                    keyEquivalent:@""];
    item.target = self;
    item.enabled = NO;
    [items addObject:item];
  }
  R[@"dismissItems"] = items;
  [controls addItem:[NSMenuItem separatorItem]];
  [controls addItemWithTitle:@"Restore suggestions and retry typing"
                      action:@selector(retrySuggestions)
               keyEquivalent:@""]
      .target = self;
  NSMenuItem *issue = [controls addItemWithTitle:@"Typing paused after two failed edits"
                                          action:nil
                                   keyEquivalent:@""];
  issue.hidden = YES;
  issue.enabled = NO;
  R[@"typingIssue"] = issue;
  R[@"writeFailures"] = [NSMutableDictionary dictionary];
  R[@"dismissals"] = [NSMutableDictionary dictionary];
  [NSWorkspace.sharedWorkspace.notificationCenter addObserver:self
                                                     selector:@selector(contextChanged:)
                                                         name:NSWorkspaceDidActivateApplicationNotification
                                                       object:nil];
  self.usedControls = [NSMutableDictionary dictionary];
  self.picks = [NSMutableDictionary dictionary];
  self.rankCache = [NSCache new];
  self.rankCache.countLimit = 48;
}
- (void)contextChanged:(NSNotification *)notification {
  R[@"activatedAt"] = @(now());
  self.contextID = nil;
  [R removeObjectForKey:@"wordUndo"];
  [R removeObjectForKey:@"wordLanguage"];
}
- (void)updateDismissMenu {
  NSRunningApplication *app = NSWorkspace.sharedWorkspace.frontmostApplication;
  NSString *bid = app.bundleIdentifier ?: @"unknown.app";
  BOOL allowed = !R[@"privateMode"] && !R[@"recoveryMode"];
  NSMenuItem *issue = R[@"typingIssue"];
  issue.hidden = !allowed || [R[@"writeFailures"][bid] integerValue] < 2;
  NSArray *items = R[@"dismissItems"];
  for (NSUInteger i = 0; i < items.count; i++) {
    NSMenuItem *item = items[i];
    NSString *name = i < self.livePair.count ? self.livePair[i] : nil;
    item.enabled =
        allowed && [self canAdapt] && self.pairPID == app.processIdentifier && name && rbChoices()[name];
    if (!item.enabled) {
      item.title = @"No suggestion to dismiss";
      item.representedObject = nil;
      item.hidden = i > 0;
      continue;
    }
    item.hidden = NO;
    item.title = [@"Dismiss " stringByAppendingString:name];
    item.representedObject = @{@"pid" : @(self.pairPID), @"name" : name};
  }
}
- (void)retrySuggestions {
  NSString *bid = NSWorkspace.sharedWorkspace.frontmostApplication.bundleIdentifier ?: @"unknown.app";
  [R[@"writeFailures"] removeObjectForKey:bid];
  [R[@"dismissals"] removeObjectForKey:bid];
  [self updateDismissMenu];
  [self updateContext];
}
- (BOOL)recordDismissal:(NSString *)name bundle:(NSString *)bid time:(double)t {
  if (!name || !rbChoices()[name] || !bid.length)
    return NO;
  NSMutableDictionary *all = R[@"dismissals"];
  NSMutableDictionary *app = all[bid] ?: [NSMutableDictionary dictionary];
  BOOL repeated = app[name] != nil;
  // On a second explicit dismissal suppress until this RibbonBar session ends.
  app[name] = @(repeated ? DBL_MAX : t + 30);
  all[bid] = app;
  return repeated;
}
- (void)dismissControl:(NSMenuItem *)item {
  NSDictionary *data = item.representedObject;
  NSRunningApplication *app = NSWorkspace.sharedWorkspace.frontmostApplication;
  if (!data || ![self canAdapt] || app.processIdentifier != [data[@"pid"] intValue] ||
      self.pairPID != app.processIdentifier || ![self.livePair containsObject:data[@"name"]])
    return;
  BOOL repeated = [self recordDismissal:data[@"name"]
                                 bundle:app.bundleIdentifier ?: @"unknown.app"
                                   time:now()];
  [self flash:repeated ? @"Hidden until quit" : @"Hidden for 30s"];
  [self updateContext];
}
- (BOOL)rejectedEditIn:(NSString *)bid {
  NSInteger count = [R[@"writeFailures"][bid] integerValue] + 1;
  R[@"writeFailures"][bid] = @(count);
  return count >= 2;
}
- (void)requestContext {
  if (AXIsProcessTrusted()) {
    [self flash:@"Accessibility enabled"];
    return;
  }
  AXIsProcessTrustedWithOptions((__bridge CFDictionaryRef)
                                    @{(__bridge NSString *)kAXTrustedCheckOptionPrompt : @YES});
}
- (void)pauseLive {
  self.livePaused = !self.livePaused;
  [self resetClipboardSignal];
  [self updateContext];
}
- (BOOL)canAdapt {
  return !R[@"privateMode"] && !R[@"recoveryMode"] && !self.livePaused && ON("adaptive") && ON("ai") &&
         [PAGES[@"Home"] count] <= 7 && [self.page isEqual:@"Home"] && !self.resting && !R[@"surface"] &&
         !R[@"expanded"] && !R[@"activeTouch"] && !R[@"frozen"] && !self.lockUntil;
}
- (void)applyPair:(NSArray *)pair model:(BOOL)model {
  if (R[@"frozen"] || R[@"activeTouch"] || R[@"surface"] || self.lockUntil)
    return;
  for (Tile *tile in self.tiles)
    if (tile.highlighted)
      return;
  if (pair.count > [OPTIONS[@"suggestionCount"] integerValue])
    pair = [pair subarrayWithRange:NSMakeRange(0, [OPTIONS[@"suggestionCount"] integerValue])];
  BOOL missing = pair.count && [PAGES[@"Home"] count] <= 7 && !R[@"expanded"] &&
                 ![[self.tiles valueForKey:@"uid"] containsObject:@"live.left"];
  // Keep the same physical positions when the model merely reverses the two choices.
  if (pair.count == 2 && self.pairPID == self.livePID &&
      [[NSSet setWithArray:pair] isEqual:[NSSet setWithArray:self.livePair ?: @[]]])
    pair = self.livePair;
  if (!missing && [self.livePair isEqual:pair] && self.ranked == model && self.pairPID == self.livePID)
    return;
  BOOL inplace = ON("stableSlots") && self.livePair.count && pair.count && !missing &&
                 [self.page isEqual:@"Home"] && canvasOf(self.row).active &&
                 [[self.tiles valueForKey:@"uid"] containsObject:@"live.left"];
  self.livePair = pair;
  self.ranked = model;
  self.pairPID = self.livePID;
  [self updateDismissMenu];
  if (inplace) {
    for (Tile *tile in self.tiles)
      if ([tile.uid isEqual:@"live.left"] || [tile.uid isEqual:@"live.right"]) {
        tile.hidden = NO;
        tile.enabled = YES;
        tile.accessibilityElement = YES;
        tile.modelPick = model;
        tile.recommendation = nil;
        tile.image = nil;
        tile.title = @"";
        [self paintLive:tile];
        tile.layer.backgroundColor = nil;
      }
    RBCanvas *canvas = canvasOf(self.row);
    canvas.outgoing = nil;
    canvas.sceneName =
        [pair.firstObject hasPrefix:@"word/"] ? @"page.Home.0..0.writing" : @"page.Home.0..0.controls";
    canvas.needsDisplay = YES;
    return;
  }
  if ([self.page isEqual:@"Home"] && !R[@"expanded"])
    [self render];
}
- (void)updateContext {
  if (R[@"privateMode"] || R[@"recoveryMode"]) {
    [R removeObjectForKey:@"wordUndo"];
    [R removeObjectForKey:@"wordLanguage"];
    self.sample = nil;
    self.suggestedWords = nil;
    self.watchingText = NO;
    self.contextID = nil;
    if (self.livePair.count)
      [self applyPair:@[] model:NO];
    [self updateDismissMenu];
    return;
  }
  NSRunningApplication *app = NSWorkspace.sharedWorkspace.frontmostApplication;
  if (!app || self.probing || self.resting || R[@"activeTouch"] || R[@"frozen"] || self.lockUntil)
    return;
  if (R[@"expanded"] || R[@"surface"] || ![self.page isEqual:@"Home"]) {
    [R removeObjectForKey:@"wordUndo"];
    self.sample = nil;
    self.suggestedWords = nil;
    self.watchingText = NO;
    if ([self.livePair.firstObject hasPrefix:@"word/"])
      [self clearContext];
    return;
  }
  if (![self canAdapt] || app.processIdentifier == NSProcessInfo.processInfo.processIdentifier ||
      [OPTIONS[@"excludedApps"] containsObject:app.bundleIdentifier ?: @""]) {
    [R removeObjectForKey:@"wordUndo"];
    self.sample = nil;
    self.suggestedWords = nil;
    self.watchingText = NO;
    self.contextID = nil;
    if (self.livePair.count)
      [self applyPair:@[] model:NO];
    self.liveStatus.title = self.livePaused || !ON("adaptive") || !ON("ai")
                                ? @"Suggestions paused"
                                : @"Suggestions · waiting for Home";
    return;
  }
  pid_t pid = app.processIdentifier;
  NSString *bid = app.bundleIdentifier ?: @"unknown.app";
  BOOL trusted = AXIsProcessTrusted();
  NSNumber *permission = @(trusted);
  if (![permission isEqual:R[@"permission"]]) {
    R[@"permission"] = permission;
    [NSUserDefaults.standardUserDefaults setBool:trusted forKey:@"AccessibilityAvailable"];
  }
  BOOL typing =
      ON("wordBar") && trusted && !rbNoProse(bid, OPTIONS) && [R[@"writeFailures"][bid] integerValue] < 2;
  if (!trusted) {
    [R removeObjectForKey:@"wordUndo"];
    self.sample = nil;
    self.suggestedWords = nil;
    self.watchingText = NO;
    [self considerApp:bid pid:pid role:@"app" trusted:NO];
    return;
  }
  self.probing = YES;
  NSInteger editVersion = [R[@"editVersion"] integerValue];
  dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
    NSString *role = trusted ? rbRole(pid) : @"app";
    NSDictionary *sample = typing && [role isEqual:@"typing"] ? rbSample(pid) : nil;
    dispatch_async(dispatch_get_main_queue(), ^{
      self.probing = NO;
      if (editVersion != [R[@"editVersion"] integerValue]) {
        [self updateContext];
        return;
      }
      if (!self.canAdapt || pid != NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier)
        return;
      if ([OPTIONS[@"excludedApps"] containsObject:bid])
        return;
      self.watchingText = typing && [role isEqual:@"typing"];
      NSString *language = sample && rbFollowLanguage ? rbInputLanguage() : @"";
      if (!sample || !ON("undoWord") || !rbUndoMatches(R[@"wordUndo"], sample, now()))
        [R removeObjectForKey:@"wordUndo"];
      if (!sample || !ON("wordBar") || [R[@"writeFailures"][bid] integerValue] >= 2) {
        self.sample = nil;
        self.suggestedWords = nil;
        [R removeObjectForKey:@"wordUndo"];
      } else if (![sample isEqual:self.sample] || ![R[@"wordLanguage"] isEqual:language]) {
        R[@"wordLanguage"] = language;
        self.sample = sample;
        self.suggestedWords = rbWords(sample[@"prefix"]);
      }
      if (self.suggestedWords || R[@"wordUndo"]) {
        self.livePID = pid;
        self.contextID = nil;
        NSMutableArray *words = [NSMutableArray array];
        if (R[@"wordUndo"])
          [words addObject:@"word/↶"];
        for (NSString *word in self.suggestedWords[@"words"]) {
          [words addObject:[@"word/" stringByAppendingString:word]];
          if (words.count == 2)
            break;
        }
        self.liveStatus.title = R[@"wordUndo"]
                                    ? @"Typing · Undo available"
                                    : [@"Typing · " stringByAppendingString:self.suggestedWords[@"type"]];
        [self applyPair:words model:NO];
        return;
      }
      [self considerApp:bid pid:pid role:role trusted:trusted];
    });
  });
}
- (NSArray *)availableControls:(NSArray *)source pid:(pid_t)pid {
  NSMutableArray *out = [NSMutableArray array];
  NSMutableSet *pinned = [NSMutableSet set];
  if (ON("avoidPinned"))
    for (NSString *uid in PAGES[@"Home"]) {
      NSString *title = A[uid][@"label"];
      if (title.length)
        [pinned addObject:title.lowercaseString];
    }
  double time = now(), delay = [OPTIONS[@"suggestionRest"] doubleValue];
  for (NSString *key in self.usedControls.allKeys)
    if (time - [self.usedControls[key] doubleValue] >= delay)
      [self.usedControls removeObjectForKey:key];
  NSString *bid = NSWorkspace.sharedWorkspace.frontmostApplication.bundleIdentifier ?: @"unknown.app";
  for (NSString *name in source) {
    if ([R[@"dismissals"][bid][name] doubleValue] > time)
      continue;
    if ([pinned containsObject:name.lowercaseString])
      continue;
    if (self.usedControls[[NSString stringWithFormat:@"%d/%@", pid, name]])
      continue;
    [out addObject:name];
  }
  return out;
}
- (NSArray *)personalize:(NSArray *)preferred choices:(NSArray *)choices {
  if (!ON("learnPicks") || !self.pickScope)
    return preferred;
  NSDictionary *counts = self.picks[self.pickScope];
  NSString *best = nil;
  int hits = 1;
  for (NSString *candidate in choices)
    if ([counts[candidate] intValue] > hits) {
      best = candidate;
      hits = [counts[candidate] intValue];
    }
  if (!best || [preferred containsObject:best])
    return preferred;
  return @[ preferred.firstObject, best ];
}
- (void)considerApp:(NSString *)bid pid:(pid_t)pid role:(NSString *)role trusted:(BOOL)trusted {
  if (R[@"privateMode"] || R[@"recoveryMode"])
    return;
  if (self.livePID != pid)
    self.contextID = nil;
  self.livePID = pid;
  self.pickScope = [NSString stringWithFormat:@"%@/%@", bid, role];
  if ([role isEqual:@"secure"] || [role isEqual:@"dialog"]) {
    self.contextID = nil;
    [self applyPair:@[] model:NO];
    self.liveStatus.title = @"Suggestions hidden";
    return;
  }
  if ([role isEqual:@"selection"] && !ON("selectionTools"))
    role = @"app";
  BOOL selection = trusted && ON("selectionTools") && [role isEqual:@"selection"];
  if (selection && ON("aiToolbar") && ON("ai") && rbAIApp(bid, OPTIONS[@"aiBundles"])) {
    self.contextID = nil;
    NSArray *copy = [self availableControls:@[ @"Copy" ] pid:pid];
    [self applyPair:[@[ @"special/ai" ] arrayByAddingObjectsFromArray:copy] model:NO];
    self.liveStatus.title = @"AI tools · review selection";
    return;
  }
  BOOL code = ON("quietCode") && rbCode(bid);
  if (!selection && [self priorityForApp:bid pid:pid role:role]) {
    self.contextID = nil;
    return;
  }
  BOOL recent = NO;
  if (ON("copySignal")) {
    NSInteger counter = NSPasteboard.generalPasteboard.changeCount;
    if (self.clipCounter && counter != self.clipCounter)
      self.clipUntil = now() + 10;
    self.clipCounter = counter;
    recent = now() < self.clipUntil;
  }
  NSArray *choices = [self availableControls:rbCandidates(bid, role, trusted, recent, OPTIONS) pid:pid];
  if (!selection && [R[@"writeFailures"][bid] integerValue] >= 2)
    choices = [self availableControls:rbCandidates(bid, @"app", trusted, recent, OPTIONS) pid:pid];
  if (selection || code) {
    NSMutableArray *direct = [NSMutableArray array];
    NSArray *ordered = selection ? @[ @"Copy", @"Find" ]
                       : trusted ? @[ @"Find", @"Next tab" ]
                                 : @[ @"System", @"Focus" ];
    for (NSString *action in ordered)
      if ([choices containsObject:action])
        [direct addObject:action];
    if (direct.count) {
      self.contextID = nil;
      [self applyPair:direct model:NO];
      self.liveStatus.title = selection ? @"Selection · Copy and Find"
                              : trusted ? @"Code navigation"
                                        : @"Code · enable Accessibility for navigation";
      return;
    }
  }
  BOOL weak = ON("focusSuggestions") && rbWeakPair(choices, role, recent, self.picks[self.pickScope]);
  if (choices.count < 2) {
    self.contextID = nil;
    [self applyPair:choices model:NO];
    self.liveStatus.title = choices.count ? @"One available action" : @"Suggestions hidden";
    return;
  }
  NSString *key =
      [NSString stringWithFormat:@"%@/%@/%d/%@", bid, role, recent, [choices componentsJoinedByString:@","]];
  if (![self.contextID isEqual:key]) {
    self.contextID = key;
    self.stableSince = now();
  }
  NSArray *cached = [self.rankCache objectForKey:key];
  NSString *detail = trusted         ? role
                     : ON("wordBar") ? @"app only · enable Accessibility for typing"
                                     : @"app only";
  if (cached) {
    self.liveStatus.title = [NSString stringWithFormat:@"On-device AI · %@", detail];
    NSArray *pair = [self personalize:cached choices:choices];
    [self applyPair:weak ? @[ pair.firstObject ] : pair model:YES];
    return;
  }
  NSArray *pair = [self personalize:[choices subarrayWithRange:NSMakeRange(0, 2)] choices:choices];
  [self applyPair:weak ? @[ pair.firstObject ] : pair model:NO];
  self.liveStatus.title = [NSString stringWithFormat:@"Local rules · %@", detail];
  if (self.ranking || self.retryAfter > now() ||
      !rbReadyToRank(now(), self.stableSince, [R[@"activatedAt"] doubleValue],
                     [OPTIONS[@"smartDelay"] doubleValue]))
    return;
#if defined(__arm64__)
  if (NSProcessInfo.processInfo.operatingSystemVersion.majorVersion < 26)
    return;
  NSString *path = [NSBundle.mainBundle.bundlePath stringByAppendingPathComponent:@"Contents/Helpers/Ask"];
  if (![NSFileManager.defaultManager isExecutableFileAtPath:path])
    return;
  self.ranking = YES;
  NSMutableString *prompt = [NSMutableString
      stringWithFormat:@"App bundle %@, activity %@, recent copy signal %@. Choices:", shortLabel(bid, 115),
                       role, recent ? @"yes" : @"no"];
  for (NSUInteger i = 0; i < choices.count; i++)
    [prompt appendFormat:@" %lu %@", i, choices[i]];
  dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
    NSArray *pair = rbRank(path, prompt, choices);
    dispatch_async(dispatch_get_main_queue(), ^{
      self.ranking = NO;
      if (pair)
        [self.rankCache setObject:pair forKey:key];
      else
        self.retryAfter = now() + 40;
      // Recheck the focused role before showing an asynchronous result.
      [self updateContext];
    });
  });
#endif
}
- (void)injectLive:(NSMutableArray *)ids {
  if (!self.canAdapt || !self.livePair.count || ids.count > 8 ||
      self.pairPID != NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier)
    return;
  NSUInteger center = [ids indexOfObject:@"m1"];
  if (center == NSNotFound)
    center = ids.count / 2;
  [ids insertObject:@"live.left" atIndex:center];
  if (self.livePair.count > 1 || (ON("stableSlots") && [OPTIONS[@"suggestionCount"] integerValue] > 1) ||
      ([self.livePair.firstObject hasPrefix:@"word/"] && [OPTIONS[@"suggestionCount"] integerValue] > 1))
    [ids insertObject:@"live.right" atIndex:MIN(ids.count, center + 2)];
}
- (void)paintLive:(Tile *)b {
  NSInteger i = [b.uid isEqual:@"live.left"] ? 0 : 1;
  if (i >= self.livePair.count) {
    b.enabled = NO;
    b.accessibilityElement = NO;
    b.hidden = YES;
    return;
  }
  NSString *label = self.livePair[i];
  NSArray *spec = rbChoices()[label];
  b.recommendation = label;
  b.appPID = self.pairPID;
  if ([self paintPriority:b])
    return;
  if ([label isEqual:@"word/↶"]) {
    b.image = [NSImage imageWithSystemSymbolName:@"arrow.uturn.backward"
                        accessibilityDescription:@"Undo word correction"];
    b.imagePosition = NSImageLeft;
    b.title = @" Undo";
    b.font = [NSFont systemFontOfSize:12 weight:NSFontWeightMedium];
    b.accessibilityLabel = @"Undo word correction";
    b.contentTintColor = rgb(OPTIONS[@"canvasAccent"]);
    return;
  }
  if ([label hasPrefix:@"word/"]) {
    b.title = [label substringFromIndex:5];
    b.image = nil;
    b.imagePosition = NSNoImage;
    b.font = [NSFont systemFontOfSize:13 weight:i ? NSFontWeightRegular : NSFontWeightSemibold];
    b.accessibilityLabel = [NSString stringWithFormat:@"%@, %@", self.suggestedWords[@"type"], b.title];
    b.contentTintColor = i ? rgb(@"DBE6F4") : rgb(OPTIONS[@"canvasAccent"]);
    return;
  }
  b.image = [NSImage imageWithSystemSymbolName:spec.firstObject accessibilityDescription:label];
  b.imagePosition = b.bounds.size.width > 78 ? NSImageLeft : NSImageOnly;
  b.title = [@" " stringByAppendingString:label];
  b.accessibilityLabel = label;
  b.font = [NSFont systemFontOfSize:b.bounds.size.width < 102 ? 11 : 12 weight:NSFontWeightMedium];
  b.contentTintColor = self.ranked ? rgb(@"98E9D1") : rgb(@"C3D7F2");
  b.layer.backgroundColor = [b.contentTintColor colorWithAlphaComponent:.105].CGColor;
  b.layer.cornerRadius = 9;
}
- (void)performRecommendation:(Tile *)tile {
  NSString *name = tile.recommendation;
  if ([OPTIONS[@"excludedApps"]
          containsObject:NSWorkspace.sharedWorkspace.frontmostApplication.bundleIdentifier ?: @""] ||
      !self.canAdapt || tile.appPID != NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier ||
      ![self.livePair containsObject:name]) {
    [self updateContext];
    return;
  }
  if ([self handlePriority:tile])
    return;
  BOOL undo = [name isEqual:@"word/↶"];
  if (undo || [name hasPrefix:@"word/"]) {
    NSString *bid = NSWorkspace.sharedWorkspace.frontmostApplication.bundleIdentifier ?: @"unknown.app";
    NSDictionary *record = R[@"wordUndo"];
    NSDictionary *sample = self.sample;
    NSString *replace = undo ? record[@"inserted"] : self.suggestedWords[@"replace"];
    NSString *text =
        undo ? record[@"old"]
             : rbInsertion(sample, self.suggestedWords, [name substringFromIndex:5], ON("wordSpace"));
    RBWriteResult result = RBWriteStale;
    R[@"editVersion"] = @([R[@"editVersion"] integerValue] + 1);
    if (ON("wordBar") && !rbNoProse(bid, OPTIONS) && [R[@"writeFailures"][bid] integerValue] < 2 &&
        (!undo || (ON("undoWord") &&rbUndoMatches(record, sample, now()))))
      result = rbReplace(sample, replace, text);
    [R removeObjectForKey:@"wordUndo"];
    if (result == RBWriteOK) {
      [R[@"writeFailures"] removeObjectForKey:bid];
      if (!undo && ON("undoWord"))
        R[@"wordUndo"] = rbUndoRecord(sample, replace, text, now());
    } else if (result == RBWriteRejected) {
      BOOL paused = [self rejectedEditIn:bid];
      [self flash:paused ? @"Typing paused here · app rejected edits" : @"App rejected this edit"];
      [self updateDismissMenu];
    } else
      [self flash:@"Word or field changed"];
    self.sample = nil;
    self.suggestedWords = nil;
    [self updateContext];
    return;
  }
  NSArray *spec = rbChoices()[name];
  if (!spec)
    return;
  NSString *kind = spec[1];
  id value = spec[2];
  if ([kind isEqual:@"key"]) {
    NSString *role = rbRole(tile.appPID);
    NSString *bundle = NSWorkspace.sharedWorkspace.frontmostApplication.bundleIdentifier ?: @"";
    if (![rbCandidates(bundle, role, AXIsProcessTrusted(), NO, OPTIONS) containsObject:name] ||
        tile.appPID != NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier) {
      [self updateContext];
      return;
    }
    [self shortcut:value];
  } else if ([kind isEqual:@"tool"])
    [self chooseTool:value];
  else if ([kind isEqual:@"page"] && PAGES[value])
    [self go:value];
  else if ([kind isEqual:@"open"]) {
    NSURL *url = [NSWorkspace.sharedWorkspace URLForApplicationWithBundleIdentifier:value];
    if (url)
      [NSWorkspace.sharedWorkspace openURL:url];
  } else if ([kind isEqual:@"downloads"]) {
    NSURL *url = [NSFileManager.defaultManager URLsForDirectory:NSDownloadsDirectory
                                                      inDomains:NSUserDomainMask]
                     .firstObject;
    if (url)
      [NSWorkspace.sharedWorkspace openURL:url];
  } else if ([kind isEqual:@"media"]) {
    tile.tag = 7 + [value intValue];
    [self tap:tile];
  }
  if (ON("learnPicks") && self.pickScope) {
    if (self.picks.count >= 96 && !self.picks[self.pickScope])
      [self.picks removeAllObjects];
    NSMutableDictionary *counts = self.picks[self.pickScope] ?: [NSMutableDictionary dictionary];
    counts[name] = @([counts[name] intValue] + 1);
    self.picks[self.pickScope] = counts;
  }
  if ([OPTIONS[@"suggestionRest"] doubleValue] > 0 && ![kind isEqual:@"media"] &&
      ![name isEqual:@"Zoom in"] && ![name isEqual:@"Next tab"] &&
      ![self.pickScope hasSuffix:@"/selection"]) {
    self.usedControls[[NSString stringWithFormat:@"%d/%@", tile.appPID, name]] = @(now());
  }
}
