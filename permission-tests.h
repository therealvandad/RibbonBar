{
  // Exercise all permission states without requesting access or opening System Settings.
  assert(rbPermissionRows().count == 6);
  assert([rbAutomationStatus(noErr) isEqual:@"Allowed"]);
  assert([rbAutomationStatus(errAEEventNotPermitted) isEqual:@"Settings"]);
  assert(rbAccessCanAsk(rbAutomationStatus(errAEEventWouldRequireUserConsent)));
  assert(rbAccessCanAsk(rbAutomationStatus(procNotFound)));
  assert(!rbAccessCanAsk(@"Not installed") && !rbAccessCanAsk(@"Allowed"));
  Ribbon *panelOwner = [Ribbon new];
  panelOwner.runtime = [NSMutableDictionary dictionary];
  NSWindow *win = [panelOwner permissionPanel];
  assert(win && !win.visible && win == [panelOwner permissionPanel]);
  NSArray *states = @[ @"Ask", @"Allowed", @"Open app", @"Not installed", @"Settings", @"Retry" ];
  for (NSUInteger i = 0; i < states.count; i++)
    panelOwner.runtime[@"accessStates"][@(i)] = states[i];
  [panelOwner updatePermissionPanel];
  NSArray<NSButton *> *buttons = panelOwner.runtime[@"permissionButtons"];
  assert(buttons.count == 6 && buttons[0].enabled && !buttons[1].enabled && buttons[2].enabled &&
         !buttons[3].enabled && buttons[4].enabled && buttons[5].enabled);
  assert([buttons[4].accessibilityLabel containsString:@"Microphone"]);
  win.appearance = [NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
  win.contentView.wantsLayer = YES;
  win.contentView.layer.backgroundColor = [NSColor colorWithWhite:.145 alpha:1].CGColor;
  [win.contentView layoutSubtreeIfNeeded];
  NSBitmapImageRep *pic = [win.contentView bitmapImageRepForCachingDisplayInRect:win.contentView.bounds];
  if (pic) {
    [win.contentView cacheDisplayInRect:win.contentView.bounds toBitmapImageRep:pic];
    [[pic representationUsingType:NSBitmapImageFileTypePNG
                       properties:@{}] writeToFile:@"build/permission-example.png" atomically:YES];
  }
  panelOwner.runtime[@"accessFlow"] = [NSMutableIndexSet indexSet];
  panelOwner.runtime[@"accessPending"] = @0;
  [panelOwner updatePermissionPanel];
  assert(buttons[0].enabled && !buttons[2].enabled && [buttons[0].title isEqual:@"Open Settings"]);
  [panelOwner togglePermissionSetup];
  assert(!panelOwner.runtime[@"accessPending"] && !panelOwner.runtime[@"accessFlow"]);
  NSLog(@"Permissions panel, consent states and setup cancellation passed");
}
