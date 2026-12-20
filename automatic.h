// No background key events or synthetic taps. Idle timers only change RibbonBar itself.
- (BOOL)busyBar {
  if (R[@"activeTouch"] || R[@"frozen"] || self.lockUntil || NSEvent.pressedMouseButtons)
    return YES;
  for (NSView *v in self.row.subviews) {
    if ([v isKindOfClass:NSControl.class] && [(NSControl *)v isHighlighted])
      return YES;
    if ([v isKindOfClass:RBPad.class] && [(RBPad *)v tracking])
      return YES;
  }
  return NO;
}
- (void)resetInteraction {
  Tile *key = R[@"frozen"];
  key.finger = nil;
  [key highlight:NO];
  [R[@"overlay"] removeFromSuperview];
  [R removeObjectsForKeys:@[
    @"frozen", @"startX", @"detour", @"picked", @"overlay", @"sliding", @"activeTouch", @"pendingSurface",
    @"titleTap", @"lastContact"
  ]];
  for (NSView *view in self.row.subviews) {
    if ([view isKindOfClass:RBPad.class]) {
      RBPad *pad = (RBPad *)view;
      pad.tracking = NO;
      pad.finger = nil;
    }
  }
  self.row.needsDisplay = YES;
}
- (void)automationTick {
  if (self.resting || self.lockUntil)
    return;
  if (now() > [R[@"pollAfter"] doubleValue]) {
    R[@"pollAfter"] = @(now() + .65);
    if ([self busyBar])
      [self applyEnvironment];
    else
      [self pollSignals];
  }
  double time = now();
  RBCanvas *canvas = canvasOf(self.row);
  if (canvas && canvas.reduced != self.reduced) {
    canvas.reduced = self.reduced;
    if (canvas.reduced) {
      [canvas.frames invalidate];
      canvas.frames = nil;
      canvas.outgoing = nil;
    }
    canvas.needsDisplay = YES;
  }
  if ((R[@"frozen"] || R[@"activeTouch"]) && R[@"lastContact"] &&
      time - [R[@"lastContact"] doubleValue] > 15 && ON("releaseStuck") && !self.onExit) {
    [self resetInteraction];
    if (R[@"surface"])
      [self baseStrip];
    else
      [self render];
    return;
  }
  if (R[@"deferredActivation"] && ![self busyBar]) {
    [R removeObjectForKey:@"deferredActivation"];
    [self activated:nil];
    return;
  }
  if (!R[@"expanded"] || R[@"surface"] || !R[@"adjustedAt"])
    return;
  double wait = [OPTIONS[@"collapseAfter"] doubleValue];
  if (wait <= 0 || time - [R[@"adjustedAt"] doubleValue] < wait || R[@"undoTile"] || [self busyBar])
    return;
  [R removeObjectsForKeys:@[ @"expanded", @"adjustedAt" ]];
  [self render];
  [self updateContext];
}
- (void)clearContext {
  [R removeObjectForKey:@"wordUndo"];
  self.sample = nil;
  self.suggestedWords = nil;
  self.watchingText = NO;
  self.contextID = nil;
  self.pickScope = nil;
  self.livePair = nil;
  self.livePID = 0;
  self.pairPID = 0;
  self.ranked = NO;
  self.nextProbe = 0;
}
- (void)pollAttachment {
  if (self.resting || !self.visible || !self.bar || !ON("restoreAttachment"))
    return;
  if (self.bar.visible) {
    R[@"attachedOnce"] = @YES;
    [R removeObjectForKey:@"detachedAt"];
    return;
  }
  // Only act after observing an actual attached -> detached transition.
  if (!R[@"attachedOnce"] || [self busyBar])
    return;
  if (!R[@"detachedAt"]) {
    R[@"detachedAt"] = @(now());
    return;
  }
  NSString *front = NSWorkspace.sharedWorkspace.frontmostApplication.bundleIdentifier;
  if (!front.length || [front isEqual:@"com.apple.loginwindow"] ||
      [front isEqual:@"com.apple.SecurityAgent"] || now() - [R[@"detachedAt"] doubleValue] < 3 ||
      now() - self.lastRepair < 15)
    return;
  [R removeObjectsForKeys:@[ @"attachedOnce", @"detachedAt" ]];
  [self refreshBar];
}
