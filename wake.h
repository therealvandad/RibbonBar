- (void)wakeEvent:(NSString *)message {
  NSString *log = [NSString stringWithContentsOfFile:path(@"wake.log") encoding:4 error:nil] ?: @"";
  if (log.length > 12000)
    log = @"";
  [[log stringByAppendingFormat:@"%@  %@\n", NSDate.date, message] writeToFile:path(@"wake.log")
                                                                    atomically:YES
                                                                      encoding:4
                                                                         error:nil];
}
- (void)cancelPendingRepairs {
  for (NSString *name in @[ @"restoreVisibleBar", @"refreshBar", @"verifyRepair" ])
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:NSSelectorFromString(name) object:nil];
  self.repairPending = NO;
}
- (void)pauseRepairs:(NSString *)problem {
  [self cancelPendingRepairs];
  self.repairPaused = YES;
  self.health.title = [problem stringByAppendingString:@" · Use Reconnect Touch Bar"];
  [self wakeEvent:self.health.title];
}
- (void)refreshBar {
  if (self.resting || !self.visible || !self.bar || self.repairPaused || self.repairPending)
    return;
  [self cancelPendingRepairs];
  if ([self busyBar]) {
    [self performSelector:@selector(refreshBar) withObject:nil afterDelay:2];
    return;
  }
  self.repairPending = YES;
  self.lastRepair = now();
  [self wakeEvent:@"Reconnecting"];
  [NSTouchBar dismissSystemModalTouchBar:self.bar];
  presence((__bridge CFStringRef)key, YES);
  [self render];
  [self performSelector:@selector(restoreVisibleBar) withObject:nil afterDelay:.35];
}
- (void)restoreVisibleBar {
  if (!self.visible || self.resting || self.repairPaused) {
    self.repairPending = NO;
    return;
  }
  [self show];
  [self performSelector:@selector(verifyRepair) withObject:nil afterDelay:3];
}
- (void)verifyRepair {
  self.repairPending = NO;
  if (self.resting || !self.visible || self.repairPaused)
    return;
  pid_t server, strip;
  barProcesses(&server, &strip);
  self.serverPID = server;
  self.stripPID = strip;
  NSString *failure = rbRepairProblem(server, strip, self.observedAttachment, self.bar.visible);
  if (!failure) {
    self.missed = 0;
    self.failedRepairs = 0;
    self.health.title = @"Touch Bar services running";
    return;
  }
  self.failedRepairs++;
  if (self.failedRepairs >= rbRepairLimit) {
    [self pauseRepairs:failure];
    return;
  }
  self.health.title = @"Reconnecting to Touch Bar…";
  [self performSelector:@selector(refreshBar) withObject:nil afterDelay:4 * self.failedRepairs];
}
- (void)repairManually {
  if (self.repairPending)
    return;
  self.visible = YES;
  self.repairPaused = NO;
  self.failedRepairs = 0;
  self.missed = 0;
  self.health.title = @"Reconnecting to Touch Bar…";
  [self refreshBar];
}
- (void)checkHealth {
  if (self.resting || self.repairPaused || self.repairPending)
    return;
  pid_t server, strip;
  barProcesses(&server, &strip);
  BOOL change = (self.serverPID && self.serverPID != server) || (self.stripPID && self.stripPID != strip) ||
                self.missed;
  self.serverPID = server;
  self.stripPID = strip;
  if (!strip || !server) {
    self.missed++;
    self.health.title = @"Waiting for macOS Touch Bar";
    if (self.missed >= rbRepairLimit && self.visible)
      [self pauseRepairs:rbRepairProblem(server, strip, NO, NO)];
    return;
  }
  self.missed = 0;
  if (!self.failedRepairs)
    self.health.title = @"Touch Bar services running";
  if (change && self.visible && now() - self.lastRepair > 3)
    [self refreshBar];
}
- (void)rest:(NSNotification *)n {
  [self resetClipboardSignal];
  self.resting = YES;
  [self.runtime removeObjectsForKeys:@[ @"accessFlow", @"accessPending", @"accessRead" ]];
  [self cancelPendingRepairs];
  [self resetInteraction];
  [self clearContext];
  [self.runtime removeObjectsForKeys:@[
    @"expanded", @"adjustedAt", @"deferredActivation", @"detachedAt", @"attachedOnce"
  ]];
  if (!self.lockUntil)
    [self baseStrip];
}
- (void)resume:(NSNotification *)n {
  [self resetClipboardSignal];
  self.resting = NO;
  [self refreshPermissions];
  if (self.runtime)
    [self activated:nil];
  [self wakeEvent:@"Wake or active session"];
  if (self.repairPaused)
    return;
  [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(refreshBar) object:nil];
  [self performSelector:@selector(refreshBar) withObject:nil afterDelay:2];
}
- (void)watchBar:(NSMenu *)menu {
  self.health = [menu insertItemWithTitle:@"Checking Touch Bar…" action:nil keyEquivalent:@"" atIndex:1];
  [menu insertItemWithTitle:@"Reconnect Touch Bar"
                     action:@selector(repairManually)
              keyEquivalent:@""
                    atIndex:2]
      .target = self;
  NSNotificationCenter *nc = NSWorkspace.sharedWorkspace.notificationCenter;
  for (NSString *s in @[
         NSWorkspaceWillSleepNotification, NSWorkspaceScreensDidSleepNotification,
         NSWorkspaceSessionDidResignActiveNotification
       ])
    [nc addObserver:self selector:@selector(rest:) name:s object:nil];
  for (NSString *s in @[
         NSWorkspaceDidWakeNotification, NSWorkspaceScreensDidWakeNotification,
         NSWorkspaceSessionDidBecomeActiveNotification
       ])
    [nc addObserver:self selector:@selector(resume:) name:s object:nil];
  [self checkHealth];
  [NSTimer scheduledTimerWithTimeInterval:2
                                  repeats:YES
                                    block:^(NSTimer *t) {
                                      if (self.bar.visible)
                                        self.observedAttachment = YES;
                                      if (!self.repairPaused)
                                        [self pollAttachment];
                                    }];
  [NSTimer scheduledTimerWithTimeInterval:6
                                  repeats:YES
                                    block:^(NSTimer *t) {
                                      [self checkHealth];
                                    }];
}
