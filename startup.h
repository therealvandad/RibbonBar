// Arm the guard before reading the layout so a decoding or rendering failure also counts.
- (void)trackLayout:(NSString *)version attempts:(NSInteger)attempts {
  self.trackedLayout = version;
  if (version)
    [@{@"layout" : version, @"attempts" : @(attempts)} writeToFile:path(@"startup.plist") atomically:YES];
  [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(layoutReady) object:nil];
  if (version)
    [self performSelector:@selector(layoutReady) withObject:nil afterDelay:15];
}
- (void)layoutReady {
  if (!self.trackedLayout || R[@"recoveryMode"])
    return;
  NSDictionary *last = [NSDictionary dictionaryWithContentsOfFile:path(@"startup.plist")];
  if ([last[@"layout"] isEqual:self.trackedLayout])
    [NSFileManager.defaultManager removeItemAtPath:path(@"startup.plist") error:nil];
  self.trackedLayout = nil;
}
- (void)guardAppliedLayout {
  NSMenuItem *restore = R[@"restoreItem"];
  if (restore)
    [self.status.menu removeItem:restore];
  [R removeObjectsForKeys:@[ @"restoreItem", @"recoveryMode" ]];
  [self trackLayout:rbLayoutVersion(path(@"settings.json")) attempts:1];
}
- (BOOL)canUseControl:(NSString *)uid {
  // Audio routes and displays can change, so the existing level readers handle live devices.
  if (![R[@"noLocalModel"] boolValue])
    return YES;
  NSDictionary *a = A[uid];
  return !([a[@"kind"] isEqual:@"smart"] && [a[@"value"] isEqual:@"AI"]);
}
- (void)inspectCompatibility {
  NSString *machine = rbMachineKey();
  BOOL changed = ![machine isEqual:[NSUserDefaults.standardUserDefaults stringForKey:@"RBMachine"]];
  BOOL localAI = NO;
#if defined(__arm64__)
  localAI = NSProcessInfo.processInfo.operatingSystemVersion.majorVersion >= 26 &&
            [NSFileManager.defaultManager
                isExecutableFileAtPath:[NSBundle.mainBundle.bundlePath
                                           stringByAppendingPathComponent:@"Contents/Helpers/Ask"]];
#endif
  R[@"noLocalModel"] = @(!localAI);
  NSMutableArray *unavailable = [NSMutableArray array];
  if (!localAI)
    [unavailable addObject:@"on-device model helper"];
  if (level(YES, NO, 0) < 0)
    [unavailable addObject:@"brightness"];
  if (level(NO, NO, 0) < 0)
    [unavailable addObject:@"output volume"];
  if (!AXIsProcessTrusted())
    [unavailable addObject:@"Accessibility"];
  NSString *title =
      unavailable.count
          ? [@"Unavailable · " stringByAppendingString:[unavailable componentsJoinedByString:@", "]]
          : @"Compatibility checks passed";
  NSMenuItem *item = R[@"compatibilityItem"];
  if (!item) {
    item = [self.status.menu addItemWithTitle:title action:@selector(inspectCompatibility) keyEquivalent:@""];
    if (item)
      R[@"compatibilityItem"] = item;
    item.target = self;
  }
  item.title = title;
  item.toolTip = @"Click to recheck this Mac and its current audio and display support.";
  if (changed) {
    [self wakeEvent:[@"Compatibility checked after a system change · " stringByAppendingString:title]];
    [NSUserDefaults.standardUserDefaults setObject:machine forKey:@"RBMachine"];
  }
}
- (void)loadGuardedSettings {
  [self inspectCompatibility];
  NSString *file = path(@"settings.json");
  NSString *version = rbLayoutVersion(file);
  NSDictionary *base = load(@"default.json");
  if (!base)
    return;
  NSDictionary *last = [NSDictionary dictionaryWithContentsOfFile:path(@"startup.plist")];
  NSInteger attempts = version ? rbStartupFailures(last, version) : 0;
  if (attempts >= 2) {
    R[@"recoveryMode"] = @YES;
    self.cfg = rbMinimalLayout(base);
    NSMenuItem *restore = [self.status.menu insertItemWithTitle:@"Recovery mode · Restore layout…"
                                                         action:@selector(restoreSavedLayout)
                                                  keyEquivalent:@""
                                                        atIndex:0];
    restore.target = self;
    if (restore)
      R[@"restoreItem"] = restore;
    [self wakeEvent:@"Recovery mode after two interrupted starts with this layout"];
    return;
  }
  [self trackLayout:version attempts:attempts + 1];
  NSDictionary *saved = load(@"settings.json");
  self.cfg = coreSettings(base, saved);
  if (self.cfg == base && version) {
    NSDictionary *previous = coreSettings(base, load(@"settings.previous.json"));
    if (previous != base) {
      self.cfg = previous;
      [self wakeEvent:@"Using previous settings after layout check failed"];
    }
    // Preserve malformed settings until the user explicitly saves a new layout.
    return;
  }
  if (saved && ![saved isEqual:self.cfg]) {
    NSData *migration = [NSJSONSerialization dataWithJSONObject:self.cfg options:0 error:nil];
    if ([migration writeToFile:file atomically:YES])
      [self trackLayout:rbLayoutVersion(file) attempts:attempts + 1];
  }
}
- (void)restoreSavedLayout {
  if (!R[@"recoveryMode"] || [self busyBar])
    return;
  NSDictionary *base = load(@"default.json");
  if (!base)
    return;
  NSDictionary *previous = coreSettings(base, load(@"settings.previous.json"));
  NSAlert *prompt = [NSAlert new];
  prompt.messageText =
      previous == base ? @"Restore the default RibbonBar layout?" : @"Restore your previous layout?";
  prompt.informativeText =
      @"RibbonBar will preserve the failed settings in a separate file. Unsaved Studio edits will close.";
  [prompt addButtonWithTitle:@"Restore"];
  [prompt addButtonWithTitle:@"Cancel"];
  if ([prompt runModal] != NSAlertFirstButtonReturn)
    return;
  NSString *file = path(@"settings.json");
  NSString *archive = path([NSString stringWithFormat:@"failed-layout-%@.json", NSUUID.UUID.UUIDString]);
  NSData *data = [NSJSONSerialization dataWithJSONObject:previous options:0 error:nil];
  if (!data || ![NSFileManager.defaultManager copyItemAtPath:file toPath:archive error:nil] ||
      ![data writeToFile:file atomically:YES]) {
    [self flash:@"Restore failed"];
    return;
  }
  self.cfg = previous;
  [self guardAppliedLayout];
  [self clearContext];
  [self.rankCache removeAllObjects];
  [self.web reload];
  [self go:@"Home"];
  [self updateContext];
}
