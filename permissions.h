// The panel queries permission status only when opened. Requests always use macOS consent APIs.
static NSArray *rbPermissionRows(void) {
  static NSArray *rows;
  static dispatch_once_t once;
  dispatch_once(&once, ^{
    rows = @[
      @[
        @"Accessibility", @"Word suggestions, window controls and selected text", @"accessibility",
        @"Privacy_Accessibility"
      ],
      @[
        @"Finder", @"Preview names and work with selected files", @"folder", @"Privacy_Automation",
        @"com.apple.finder"
      ],
      @[
        @"Music", @"Adjust volume and seek in the current song", @"music.note", @"Privacy_Automation",
        @"com.apple.Music"
      ],
      @[
        @"Spotify", @"Adjust volume and seek in the current track", @"waveform", @"Privacy_Automation",
        @"com.spotify.client"
      ],
      @[ @"Microphone", @"Display input levels while the meter is open", @"mic", @"Privacy_Microphone" ],
      @[
        @"Screen Recording", @"Save a screenshot when you tap Capture", @"rectangle.dashed",
        @"Privacy_ScreenCapture"
      ]
    ];
  });
  return rows;
}
static NSString *rbAutomationStatus(OSStatus result) {
  if (!result)
    return @"Allowed";
  if (result == errAEEventWouldRequireUserConsent)
    return @"Ask";
  if (result == errAEEventNotPermitted)
    return @"Settings";
  if (result == procNotFound)
    return @"Open app";
  return @"Retry";
}
static OSStatus rbAutomationRequest(NSString *bundle, BOOL request) {
  if (![NSRunningApplication runningApplicationsWithBundleIdentifier:bundle].count)
    return procNotFound;
  NSAppleEventDescriptor *app = [NSAppleEventDescriptor descriptorWithBundleIdentifier:bundle];
  return app ? AEDeterminePermissionToAutomateTarget(app.aeDesc, typeWildCard, typeWildCard, request)
             : procNotFound;
}
static NSTextField *rbAccessLabel(NSView *view, NSRect frame, NSString *text, CGFloat size,
                                  NSFontWeight weight) {
  NSTextField *label = [NSTextField labelWithString:text];
  label.font = [NSFont systemFontOfSize:size weight:weight];
  label.frame = frame;
  label.lineBreakMode = NSLineBreakByTruncatingTail;
  [view addSubview:label];
  return label;
}
static BOOL rbAccessCanAsk(NSString *state) { return [state isEqual:@"Ask"] || [state isEqual:@"Open app"]; }
- (void)registerPermissions {
  NSMenuItem *item = [self.status.menu insertItemWithTitle:@"Permissions…"
                                                    action:@selector(showPermissions)
                                             keyEquivalent:@""
                                                   atIndex:1];
  item.target = self;
  NSUserDefaults *settings = NSUserDefaults.standardUserDefaults;
  if ([settings boolForKey:@"BeginPermissionSetupOnce"]) {
    [settings removeObjectForKey:@"BeginPermissionSetupOnce"];
    [self performSelector:@selector(beginPermissionSetup) withObject:nil afterDelay:1.2];
  }
}
- (NSWindow *)permissionPanel {
  if (R[@"permissionPanel"])
    return R[@"permissionPanel"];
  NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 622, 538)
                                                 styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable
                                                   backing:NSBackingStoreBuffered
                                                     defer:NO];
  window.title = @"RibbonBar   /   Permissions";
  window.releasedWhenClosed = NO;
  [window center];
  NSView *body = window.contentView;
  rbAccessLabel(body, NSMakeRect(26, 486, 570, 30), @"Permissions", 24, NSFontWeightSemibold);
  NSTextField *hint = rbAccessLabel(body, NSMakeRect(26, 459, 575, 20),
                                    @"Choose a feature or start setup. You approve each request in macOS.",
                                    13, NSFontWeightRegular);
  hint.textColor = NSColor.secondaryLabelColor;
  NSMutableArray *buttons = [NSMutableArray array];
  for (NSInteger i = 0; i < rbPermissionRows().count; i++) {
    NSArray *row = rbPermissionRows()[i];
    double y = 399 - i * 58;
    NSBox *line = [[NSBox alloc] initWithFrame:NSMakeRect(26, y + 50, 570, 1)];
    line.boxType = NSBoxSeparator;
    [body addSubview:line];
    NSImageView *image = [NSImageView imageViewWithImage:[NSImage imageWithSystemSymbolName:row[2]
                                                                   accessibilityDescription:nil]];
    image.symbolConfiguration = [NSImageSymbolConfiguration configurationWithPointSize:18
                                                                                weight:NSFontWeightMedium];
    image.frame = NSMakeRect(28, y + 9, 28, 28);
    image.contentTintColor = NSColor.controlAccentColor;
    [body addSubview:image];
    rbAccessLabel(body, NSMakeRect(69, y + 22, 370, 20), row[0], 14, NSFontWeightSemibold);
    rbAccessLabel(body, NSMakeRect(69, y + 3, 397, 19), row[1], 12, NSFontWeightRegular).textColor =
        NSColor.secondaryLabelColor;
    NSButton *btn = [NSButton buttonWithTitle:@"Checking…" target:self action:@selector(permissionClicked:)];
    btn.frame = NSMakeRect(465, y + 6, 133, 33);
    btn.tag = i;
    btn.enabled = NO;
    [body addSubview:btn];
    [buttons addObject:btn];
  }
  NSTextField *caption = rbAccessLabel(body, NSMakeRect(26, 71, 570, 22), @"", 12, NSFontWeightRegular);
  caption.textColor = NSColor.secondaryLabelColor;
  NSButton *refresh = [NSButton buttonWithTitle:@"Recheck" target:self action:@selector(refreshPermissions)];
  refresh.frame = NSMakeRect(20, 19, 108, 34);
  [body addSubview:refresh];
  NSButton *setup = [NSButton buttonWithTitle:@"Set Up All"
                                       target:self
                                       action:@selector(togglePermissionSetup)];
  setup.frame = NSMakeRect(447, 19, 155, 34);
  setup.bezelColor = NSColor.controlAccentColor;
  setup.toolTip =
      @"Requests each available permission in turn. Installed media players may open in the background.";
  [body addSubview:setup];
  R[@"permissionPanel"] = window;
  R[@"permissionButtons"] = buttons;
  R[@"accessSetup"] = setup;
  R[@"accessHint"] = hint;
  R[@"accessCaption"] = caption;
  R[@"accessStates"] = [NSMutableDictionary dictionary];
  RBWeak;
  [NSNotificationCenter.defaultCenter
      addObserverForName:NSWindowWillCloseNotification
                  object:window
                   queue:NSOperationQueue.mainQueue
              usingBlock:^(NSNotification *note) {
                RBStrong;
                [s.runtime[@"accessWatch"] invalidate];
                [s.runtime
                    removeObjectsForKeys:@[ @"accessWatch", @"accessFlow", @"accessPending", @"accessRead" ]];
                [s inspectCompatibility];
              }];
  [NSNotificationCenter.defaultCenter addObserverForName:NSWindowDidBecomeKeyNotification
                                                  object:window
                                                   queue:NSOperationQueue.mainQueue
                                              usingBlock:^(NSNotification *note) {
                                                RBStrong;
                                                [s refreshPermissions];
                                              }];
  return window;
}
- (void)updatePermissionPanel {
  NSDictionary *states = R[@"accessStates"];
  BOOL running = R[@"accessFlow"] != nil;
  NSButton *start = R[@"accessSetup"];
  start.title = running ? @"Stop Setup" : @"Set Up All";
  BOOL actionable = NO;
  for (NSButton *button in R[@"permissionButtons"]) {
    NSString *status = states[@(button.tag)] ?: @"Checking…";
    BOOL ok = [status isEqual:@"Allowed"];
    if (rbAccessCanAsk(status))
      actionable = YES;
    BOOL pending = [R[@"accessPending"] isEqual:@(button.tag)];
    button.title = pending ? @"Waiting…" : ok ? @"✓ Allowed" : status;
    button.enabled = !running && !R[@"accessPending"] && !ok && ![status isEqual:@"Not installed"] &&
                     ![status isEqual:@"Checking…"];
    if (pending && !button.tag) {
      button.title = @"Open Settings";
      button.enabled = YES;
    } else if (R[@"accessRead"])
      button.enabled = NO;
    button.accessibilityLabel =
        [NSString stringWithFormat:@"%@, %@", rbPermissionRows()[button.tag][0], button.title];
  }
  start.enabled = running || (actionable && !R[@"accessPending"] && !R[@"accessRead"]);
  NSTextField *hint = R[@"accessHint"];
  hint.stringValue = running ? ([R[@"accessPending"] isEqual:@0]
                                    ? @"Enable RibbonBar under Accessibility in System Settings to continue."
                                    : @"Approve each macOS request. Setup may open installed music apps.")
                             : @"Choose a feature or set up all, including installed music apps.";
  NSTextField *caption = R[@"accessCaption"];
  NSString *paste = @"Check copied links in Behavior → Automation.";
  if (@available(macOS 15.4, *)) {
    switch (NSPasteboard.generalPasteboard.accessBehavior) {
    case NSPasteboardAccessBehaviorAlwaysAllow:
      paste = @"Clipboard access is allowed. Manage link checks in Behavior → Automation.";
      break;
    case NSPasteboardAccessBehaviorAlwaysDeny:
      paste = @"Clipboard access is restricted. Check your Paste from Other Apps setting.";
      break;
    default:
      paste = @"For copied links, macOS may ask for clipboard access when you tap Check link.";
      break;
    }
  }
  caption.stringValue = paste;
  if (self.resting || ![R[@"permissionPanel"] isVisible] || !running || R[@"accessPending"] ||
      R[@"accessRead"])
    return;
  NSMutableIndexSet *seen = R[@"accessFlow"];
  for (NSUInteger i = 0; i < rbPermissionRows().count; i++) {
    if ([seen containsIndex:i] || !rbAccessCanAsk(states[@(i)]))
      continue;
    [seen addIndex:i];
    [self requestPermissionAt:i];
    return;
  }
  [R removeObjectForKey:@"accessFlow"];
  [self updatePermissionPanel];
  hint.stringValue = @"Setup finished. Review any remaining Settings or Retry buttons.";
}
- (void)refreshPermissions {
  if (![R[@"permissionPanel"] isVisible] || R[@"accessRead"] || R[@"accessPending"])
    return;
  NSMutableDictionary *states = R[@"accessStates"];
  BOOL ax = AXIsProcessTrusted();
  states[@0] = ax ? @"Allowed" : R[@"askedAX"] ? @"Settings" : @"Ask";
  [NSUserDefaults.standardUserDefaults setBool:ax forKey:@"AccessibilityAvailable"];
  AVAuthorizationStatus status = [AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeAudio];
  states[@4] = status == AVAuthorizationStatusAuthorized      ? @"Allowed"
               : status == AVAuthorizationStatusNotDetermined ? @"Ask"
                                                              : @"Settings";
  states[@5] = CGPreflightScreenCaptureAccess() ? @"Allowed" : R[@"askedScreen"] ? @"Settings" : @"Ask";
  id token = [NSObject new];
  R[@"accessRead"] = token;
  [self updatePermissionPanel];
  dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
    NSMutableDictionary *players = [NSMutableDictionary dictionary];
    for (NSInteger i = 1; i <= 3; i++) {
      NSString *bid = rbPermissionRows()[i][4];
      players[@(i)] = [NSWorkspace.sharedWorkspace URLForApplicationWithBundleIdentifier:bid]
                          ? rbAutomationStatus(rbAutomationRequest(bid, NO))
                          : @"Not installed";
    }
    dispatch_async(dispatch_get_main_queue(), ^{
      if (self.runtime[@"accessRead"] != token)
        return;
      [self.runtime removeObjectForKey:@"accessRead"];
      [states addEntriesFromDictionary:players];
      [self updatePermissionPanel];
    });
  });
}
- (void)showPermissions {
  NSWindow *win = [self permissionPanel];
  [win makeKeyAndOrderFront:nil];
  [NSApp activateIgnoringOtherApps:YES];
  [self refreshPermissions];
  if (R[@"accessWatch"])
    return;
  RBWeak;
  R[@"accessWatch"] = [NSTimer
      scheduledTimerWithTimeInterval:1.25
                             repeats:YES
                               block:^(NSTimer *timer) {
                                 RBStrong;
                                 if (![s.runtime[@"permissionPanel"] isVisible] || s.resting)
                                   return;
                                 if ([s.runtime[@"accessPending"] isEqual:@0]) {
                                   if (AXIsProcessTrusted())
                                     [s permissionFinished:@0];
                                 } else if (!s.runtime[@"accessPending"] && !s.runtime[@"accessFlow"]) {
                                   if (AXIsProcessTrusted() !=
                                       [s.runtime[@"accessStates"][@0] isEqual:@"Allowed"])
                                     [s refreshPermissions];
                                 }
                               }];
}
- (void)beginPermissionSetup {
  [self showPermissions];
  R[@"accessFlow"] = [NSMutableIndexSet indexSet];
  [self updatePermissionPanel];
}
- (void)togglePermissionSetup {
  if (R[@"accessFlow"]) {
    [R removeObjectForKey:@"accessFlow"];
    if ([R[@"accessPending"] isEqual:@0])
      [R removeObjectForKey:@"accessPending"];
    [self refreshPermissions];
    [self updatePermissionPanel];
  } else
    [self beginPermissionSetup];
}
- (void)permissionFinished:(NSNumber *)index {
  if (![R[@"accessPending"] isEqual:index])
    return;
  [R removeObjectForKey:@"accessPending"];
  [self refreshPermissions];
  [self inspectCompatibility];
}
- (void)permissionClicked:(NSButton *)button {
  if (!button.tag && [R[@"accessPending"] isEqual:@0]) {
    [self openPrivacyPane:@"Privacy_Accessibility"];
    return;
  }
  if (R[@"accessPending"] || R[@"accessFlow"] || R[@"accessRead"])
    return;
  NSInteger i = button.tag;
  if ([R[@"accessStates"][@(i)] isEqual:@"Settings"]) {
    [self openPrivacyPane:rbPermissionRows()[i][3]];
    return;
  }
  [self requestPermissionAt:i];
}
- (void)openPrivacyPane:(NSString *)pane {
  NSString *url = [@"x-apple.systempreferences:com.apple.preference.security?" stringByAppendingString:pane];
  [NSWorkspace.sharedWorkspace openURL:[NSURL URLWithString:url]];
}
- (void)requestPermissionAt:(NSInteger)i {
  if (self.resting || ![R[@"permissionPanel"] isVisible] || R[@"accessPending"] || i < 0 ||
      i >= rbPermissionRows().count)
    return;
  NSNumber *index = @(i);
  R[@"accessPending"] = index;
  [self updatePermissionPanel];
  if (i == 0) {
    R[@"askedAX"] = @YES;
    [self requestContext];
    if (!R[@"accessFlow"])
      [self permissionFinished:index];
    return;
  }
  if (i == 4) {
    [AVCaptureDevice requestAccessForMediaType:AVMediaTypeAudio
                             completionHandler:^(BOOL granted) {
                               dispatch_async(dispatch_get_main_queue(), ^{
                                 [self permissionFinished:index];
                               });
                             }];
    return;
  }
  if (i == 5) {
    R[@"askedScreen"] = @YES;
    CGRequestScreenCaptureAccess();
    [self permissionFinished:index];
    return;
  }
  NSString *bid = rbPermissionRows()[i][4];
  void (^ask)(void) = ^{
    if (![self.runtime[@"accessPending"] isEqual:index] || self.resting ||
        ![self.runtime[@"permissionPanel"] isVisible])
      return;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
      rbAutomationRequest(bid, YES);
      dispatch_async(dispatch_get_main_queue(), ^{
        [self permissionFinished:index];
      });
    });
  };
  if ([NSRunningApplication runningApplicationsWithBundleIdentifier:bid].count) {
    ask();
    return;
  }
  NSURL *app = [NSWorkspace.sharedWorkspace URLForApplicationWithBundleIdentifier:bid];
  if (!app) {
    [self permissionFinished:index];
    return;
  }
  NSWorkspaceOpenConfiguration *config = NSWorkspaceOpenConfiguration.configuration;
  config.activates = NO;
  [NSWorkspace.sharedWorkspace openApplicationAtURL:app
                                      configuration:config
                                  completionHandler:^(NSRunningApplication *opened, NSError *error) {
                                    dispatch_async(dispatch_get_main_queue(), ^{
                                      if (error || !opened)
                                        [self permissionFinished:index];
                                      else
                                        ask();
                                    });
                                  }];
}
