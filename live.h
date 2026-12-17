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
  self.usedControls = [NSMutableDictionary dictionary];
  self.rankCache = [NSCache new];
  self.rankCache.countLimit = 48;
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
  [self updateContext];
}
- (BOOL)canAdapt {
  return !self.livePaused && ON("adaptive") && ON("ai") && self.floating && [self.page isEqual:@"Home"] &&
         !self.resting && !R[@"surface"] && !R[@"expanded"] && !R[@"activeTouch"] && !R[@"frozen"] &&
         !self.lockUntil;
}
- (void)applyPair:(NSArray *)pair model:(BOOL)model {
  if (R[@"frozen"] || R[@"activeTouch"] || R[@"surface"] || self.lockUntil)
    return;
  for (Tile *tile in self.tiles)
    if (tile.highlighted)
      return;
  if (pair.count > [OPTIONS[@"suggestionCount"] integerValue])
    pair = [pair subarrayWithRange:NSMakeRange(0, [OPTIONS[@"suggestionCount"] integerValue])];
  BOOL missing = pair.count && self.tiles.count <= 8 && !R[@"expanded"] &&
                 ![[self.tiles valueForKey:@"uid"] containsObject:@"live.left"];
  // Keep the same physical positions when the model merely reverses the two choices.
  if (pair.count == 2 && self.pairPID == self.livePID &&
      [[NSSet setWithArray:pair] isEqual:[NSSet setWithArray:self.livePair ?: @[]]])
    pair = self.livePair;
  if (!missing && [self.livePair isEqual:pair] && self.ranked == model && self.pairPID == self.livePID)
    return;
  self.livePair = pair;
  self.ranked = model;
  self.pairPID = self.livePID;
  if ([self.page isEqual:@"Home"] && !R[@"expanded"])
    [self render];
}
- (void)updateContext {
  NSRunningApplication *app = NSWorkspace.sharedWorkspace.frontmostApplication;
  if (!app || self.probing)
    return;
  if (![self canAdapt] || app.processIdentifier == NSProcessInfo.processInfo.processIdentifier ||
      [OPTIONS[@"excludedApps"] containsObject:app.bundleIdentifier ?: @""]) {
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
  self.probing = YES;
  dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
    NSString *role = trusted ? rbRole(pid) : @"app";
    dispatch_async(dispatch_get_main_queue(), ^{
      self.probing = NO;
      if (!self.canAdapt || pid != NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier)
        return;
      if ([OPTIONS[@"excludedApps"] containsObject:bid])
        return;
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
  for (NSString *name in source) {
    if ([pinned containsObject:name.lowercaseString])
      continue;
    if (self.usedControls[[NSString stringWithFormat:@"%d/%@", pid, name]])
      continue;
    [out addObject:name];
  }
  return out;
}
- (void)considerApp:(NSString *)bid pid:(pid_t)pid role:(NSString *)role trusted:(BOOL)trusted {
  BOOL recent = NO;
  if (ON("copySignal")) {
    NSInteger counter = NSPasteboard.generalPasteboard.changeCount;
    if (self.clipCounter && counter != self.clipCounter)
      self.clipUntil = now() + 10;
    self.clipCounter = counter;
    recent = now() < self.clipUntil;
  }
  self.livePID = pid;
  NSArray *choices = [self availableControls:rbCandidates(bid, role, trusted, recent, OPTIONS) pid:pid];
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
  NSString *detail = trusted ? role : @"app only";
  if (cached) {
    self.liveStatus.title = [NSString stringWithFormat:@"On-device AI · %@", detail];
    [self applyPair:cached model:YES];
    return;
  }
  [self applyPair:[choices subarrayWithRange:NSMakeRange(0, 2)] model:NO];
  self.liveStatus.title = [NSString stringWithFormat:@"Local rules · %@", detail];
  if (self.ranking || self.retryAfter > now() ||
      now() - self.stableSince < [OPTIONS[@"smartDelay"] doubleValue])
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
  if (self.livePair.count > 1)
    [ids insertObject:@"live.right" atIndex:MIN(ids.count, center + 2)];
}
- (void)paintLive:(Tile *)b {
  NSInteger i = [b.uid isEqual:@"live.left"] ? 0 : 1;
  if (i >= self.livePair.count)
    return;
  NSString *label = self.livePair[i];
  NSArray *spec = rbChoices()[label];
  b.recommendation = label;
  b.appPID = self.pairPID;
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
  if ([OPTIONS[@"suggestionRest"] doubleValue] > 0 && ![kind isEqual:@"media"] &&
      ![name isEqual:@"Zoom in"]) {
    self.usedControls[[NSString stringWithFormat:@"%d/%@", tile.appPID, name]] = @(now());
  }
}
