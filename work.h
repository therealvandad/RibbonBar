- (void)sendWork:(NSString *)code data:(NSDictionary *)data {
  [self.workspace callAsyncJavaScript:code
                            arguments:data
                              inFrame:nil
                       inContentWorld:WKContentWorld.pageWorld
                    completionHandler:nil];
}
- (void)work:(NSString *)name {
  [self endTransient];
  R[@"workActive"] = @YES;
  if ([name isEqual:@"AI"] && !ON("ai")) {
    [self message:@"Enable on-device AI in Studio → Behavior."];
    return;
  }
  if (!self.workspace) {
    WKWebViewConfiguration *config = [WKWebViewConfiguration new];
    [config.userContentController addScriptMessageHandler:self name:@"work"];
    self.workspace = [[WKWebView alloc] initWithFrame:NSMakeRect(0, 0, 955, 620) configuration:config];
    NSWindow *win = [[NSWindow alloc] initWithContentRect:self.workspace.frame
                                                styleMask:15
                                                  backing:2
                                                    defer:NO];
    win.releasedWhenClosed = NO;
    win.contentView = self.workspace;
    win.title = @"RibbonBar   /   Workspace";
    [win center];
    R[@"workWindow"] = win;
    NSURL *url = [NSURL fileURLWithPath:resource(@"work.html")];
    [self.workspace loadFileURL:url allowingReadAccessToURL:url.URLByDeletingLastPathComponent];
  }
  [R[@"workWindow"] makeKeyAndOrderFront:nil];
  [NSApp activateIgnoringOtherApps:YES];
  if (!R[@"workReady"]) {
    R[@"queuedWork"] = name;
    return;
  }
  [self sendWork:@"openTool(tool,options)" data:@{@"tool" : name, @"options" : OPTIONS}];
}
- (void)workMessage:(WKScriptMessage *)m {
  if (!m.frameInfo.mainFrame || ![m.frameInfo.request.URL.path isEqual:resource(@"work.html")])
    return;
  id body = m.body;
  if ([body isEqual:@"ready"]) {
    R[@"workReady"] = @YES;
    [self work:R[@"queuedWork"] ?: @"Editor"];
    return;
  }
  if (![body isKindOfClass:NSDictionary.class])
    return;
  if (body[@"row"]) {
    R[@"workRow"] = body;
    if (R[@"workActive"] && [R[@"workWindow"] isVisible] && !self.lockUntil)
      [self stageTouch:body];
    return;
  }
  if (body[@"copy"]) {
    [self copyValue:body[@"copy"]];
    return;
  }
  if (body[@"save"]) {
    NSSavePanel *panel = NSSavePanel.savePanel;
    BOOL png = body[@"png"] != nil;
    panel.nameFieldStringValue = png ? @"Drawing.png" : @"Notes.txt";
    [panel beginSheetModalForWindow:R[@"workWindow"]
                  completionHandler:^(NSModalResponse result) {
                    if (result != NSModalResponseOK)
                      return;
                    NSData *data = png ? [[NSData alloc] initWithBase64EncodedString:body[@"png"] options:0]
                                       : [body[@"save"] dataUsingEncoding:4];
                    if (![data writeToURL:panel.URL atomically:YES])
                      [self flash:@"Save failed"];
                  }];
    return;
  }
  if (body[@"ask"] && ON("ai"))
    [self askLocal:body[@"ask"]];
}
- (void)answer:(NSString *)answer {
  [R removeObjectForKey:@"model"];
  [self sendWork:@"receive(answer)" data:@{@"answer" : answer}];
}
- (void)askLocal:(NSString *)prompt {
  if (R[@"model"])
    return;
  NSString *path = [NSBundle.mainBundle.bundlePath stringByAppendingPathComponent:@"Contents/Helpers/Ask"];
#if !defined(__arm64__)
  [self answer:@"The on-device assistant needs Apple silicon."];
  return;
#endif
  if (![NSFileManager.defaultManager isExecutableFileAtPath:path] ||
      NSProcessInfo.processInfo.operatingSystemVersion.majorVersion < 26) {
    [self answer:@"On-device answers need macOS 26 or newer on a supported Apple silicon Mac."];
    return;
  }
  NSTask *job = [NSTask new];
  job.launchPath = path;
  NSPipe *input = [NSPipe pipe], *output = [NSPipe pipe];
  job.standardInput = input;
  job.standardOutput = output;
  job.standardError = NSFileHandle.fileHandleWithNullDevice;
  R[@"model"] = job;
  if (![job launchAndReturnError:nil]) {
    [self answer:@"On-device AI could not start on this Mac."];
    return;
  }
  dispatch_async(dispatch_get_global_queue(0, 0), ^{
    [input.fileHandleForWriting writeData:[shortLabel(prompt, 5000) dataUsingEncoding:4] error:nil];
    [input.fileHandleForWriting closeFile];
    NSString *answer = [[NSString alloc] initWithData:output.fileHandleForReading.readDataToEndOfFile
                                             encoding:4];
    [job waitUntilExit];
    dispatch_async(dispatch_get_main_queue(), ^{
      if (R[@"model"] == job)
        [self answer:answer.length ? answer : @"Model unavailable. Check Apple Intelligence settings."];
    });
  });
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 90 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
    if (R[@"model"] == job && job.running)
      [job terminate];
  });
}
- (void)registerSmart {
  NSMenu *menu = self.status.menu;
  [menu insertItemWithTitle:@"Smart tools" action:@selector(openPalette) keyEquivalent:@"" atIndex:1].target =
      self;
  [menu insertItemWithTitle:@"Ask on this Mac…" action:@selector(askMenu) keyEquivalent:@"" atIndex:2]
      .target = self;
  [menu insertItemWithTitle:@"Unlock strip" action:@selector(unlock) keyEquivalent:@"u" atIndex:3].target =
      self;
  RBWeak;
  [NSNotificationCenter.defaultCenter
      addObserverForName:NSWindowDidBecomeKeyNotification
                  object:nil
                   queue:NSOperationQueue.mainQueue
              usingBlock:^(NSNotification *n) {
                RBStrong;
                if (n.object == s.runtime[@"workWindow"] && s.runtime[@"workRow"]) {
                  s.runtime[@"workActive"] = @YES;
                  [s stageTouch:s.runtime[@"workRow"]];
                } else if (n.object == s.runtime[@"browser"])
                  [s tabStrip];
                else if (n.object == s.studio && s.runtime[@"workActive"])
                  [s baseStrip];
              }];
  [NSNotificationCenter.defaultCenter addObserverForName:NSWindowWillCloseNotification
                                                  object:nil
                                                   queue:NSOperationQueue.mainQueue
                                              usingBlock:^(NSNotification *n) {
                                                RBStrong;
                                                if (n.object == s.runtime[@"workWindow"]) {
                                                  [s.runtime removeObjectForKey:@"workActive"];
                                                  [s sendWork:@"pauseWork()" data:@{}];
                                                  [s baseStrip];
                                                }
                                                if (n.object == s.runtime[@"browser"]) {
                                                  for (WKWebView *tab in s.runtime[@"tabs"])
                                                    [tab pauseAllMediaPlaybackWithCompletionHandler:nil];
                                                  [s baseStrip];
                                                }
                                              }];
}
- (void)askMenu {
  [self work:@"AI"];
}
