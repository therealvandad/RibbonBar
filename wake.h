- (void)wakeEvent:(NSString *)message {
  NSString *log = [NSString stringWithContentsOfFile:path(@"wake.log") encoding:4 error:nil] ?: @"";
  if (log.length > 12000)
    log = @"";
  [[log stringByAppendingFormat:@"%@  %@\n", NSDate.date, message] writeToFile:path(@"wake.log")
                                                                    atomically:YES
                                                                      encoding:4
                                                                         error:nil];
}
- (void)refreshBar {
  if (self.resting || !self.visible || !self.bar)
    return;
  self.lastRepair = now();
  [self wakeEvent:@"Reconnecting"];
  [NSTouchBar dismissSystemModalTouchBar:self.bar];
  presence((__bridge CFStringRef)key, YES);
  [self render];
  [self performSelector:@selector(restoreVisibleBar) withObject:nil afterDelay:.35];
}
- (void)restoreVisibleBar {
  if (self.visible && !self.resting)
    [self show];
}
- (void)repairManually {
  self.visible = YES;
  [self checkHealth];
  [self refreshBar];
}
- (void)checkHealth {
  if (self.resting)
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
    if (server && !strip && self.missed == 2 && self.visible) {
      NSTask *job = [NSTask new];
      job.launchPath = @"/bin/launchctl";
      job.arguments =
          @[ @"kickstart", [NSString stringWithFormat:@"gui/%u/com.apple.controlstrip", getuid()] ];
      [job launchAndReturnError:nil];
    }
    return;
  }
  self.health.title = @"Touch Bar services running";
  self.missed = 0;
  if (change && self.visible && now() - self.lastRepair > 3)
    [self refreshBar];
}
- (void)rest:(NSNotification *)n {
  self.resting = YES;
  if(self.onExit)[self baseStrip];
}
- (void)resume:(NSNotification *)n {
  self.resting = NO;
  [self wakeEvent:@"Wake or active session"];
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
  [NSTimer scheduledTimerWithTimeInterval:15
                                  repeats:YES
                                    block:^(NSTimer *t) {
                                      [self checkHealth];
                                    }];
}
