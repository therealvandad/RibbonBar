- (void)copyValue:(NSString *)s {
  if (!s) {
    [self flash:@"Check input"];
    return;
  }
  NSPasteboard *p = NSPasteboard.generalPasteboard;
  [p clearContents];
  [p setString:s forType:NSPasteboardTypeString];
  [self success];
}
- (void)utility:(int)n {
  NSDate *date = NSDate.date;
  NSDateFormatter *f = [NSDateFormatter new];
  NSCalendar *cal = [NSCalendar calendarWithIdentifier:NSCalendarIdentifierGregorian];
  NSString *s = @"";
  if ((n >= 31 && n <= 60 && n != 47 && n != 50 && n != 56 && n != 57) || n == 98) {
    s = [NSPasteboard.generalPasteboard stringForType:NSPasteboardTypeString];
    if (!s.length || s.length > 1000000) {
      [self flash:@"Copy some text first"];
      return;
    }
  }
  if (n == 8) {
    if ([NSFileManager.defaultManager fileExistsAtPath:path(@"wake.log")])
      [NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:path(@"wake.log")]];
    else
      [self flash:@"No events yet"];
    return;
  }
  if (n == 18) {
    [self go:self.lastPage ?: @"Home"];
    return;
  }
  if (n == 32 || n == 33 || n == 42 || n == 60) {
    NSArray *a = [s componentsSeparatedByCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
    int words = 0;
    for (NSString *l in a)
      if (l.length)
        words++;
    NSUInteger result = n == 32   ? [a componentsJoinedByString:@""].length
                        : n == 33 ? (words + 219) / 220
                        : n == 42 ? [s componentsSeparatedByString:@"‌"].count - 1
                                  : [s lengthOfBytesUsingEncoding:4];
    [self flash:[NSString stringWithFormat:@"%lu %@", result,
                                           n == 32   ? @"chars"
                                           : n == 33 ? @"min"
                                           : n == 42 ? @"ZWNJ"
                                                     : @"bytes"]];
    return;
  }
  if (n == 47)
    s = V[@"persian"];
  if (n == 50) {
    f.timeZone = [NSTimeZone timeZoneForSecondsFromGMT:0];
    f.dateFormat = @"HH:mm";
    [self flash:[NSString stringWithFormat:@"%@ • UTC %@", V[@"live2"], [f stringFromDate:date]]];
    return;
  }
  if (n == 53 || n == 54) {
    id obj = [NSJSONSerialization JSONObjectWithData:[s dataUsingEncoding:4]
                                             options:NSJSONReadingFragmentsAllowed
                                               error:nil];
    [self flash:!obj      ? @"Invalid JSON"
                : n == 53 ? @"Valid JSON"
                : [obj respondsToSelector:@selector(count)]
                    ? [NSString stringWithFormat:@"%lu entries", (unsigned long)[obj count]]
                    : @"Scalar"];
    return;
  }
  if (n == 55) {
    NSScanner *scan = [NSScanner scannerWithString:s];
    double d;
    if (![scan scanDouble:&d] || !scan.atEnd || !isfinite(d) || fabs(d) > 1e11) {
      [self flash:@"Use epoch seconds"];
      return;
    }
    f.dateFormat = @"yyyy-MM-dd HH:mm:ss Z";
    [self copyValue:[f stringFromDate:[NSDate dateWithTimeIntervalSince1970:d]]];
    return;
  }
  if (n == 56 || n == 57) {
    [self copyValue:n == 56 ? [@((long)date.timeIntervalSince1970) stringValue] : NSUUID.UUID.UUIDString];
    return;
  }
  if (n >= 31 && n <= 60) {
    [self copyValue:convertText(n, s)];
    return;
  }
  if (n == 61 || n == 62 || n == 73) {
    self.deadline = now() + (n == 61 ? 90 : n == 62 ? 180 : 60);
    [self go:@"Focus"];
    return;
  }
  if (n == 63 || n == 65) {
    int d = n == 63 ? 30 : -30;
    if (self.deadline)
      self.deadline = MAX(now() + 1, self.deadline + d);
    else
      self.remaining = MAX(1, self.remaining + d);
    [self flash:duration(self.deadline ? ceil(self.deadline - now()) : self.remaining)];
    return;
  }
  if (n == 64) {
    if (self.watchStart) {
      self.watchTotal += now() - self.watchStart;
      self.watchStart = 0;
    }
    [self flash:duration(self.watchTotal)];
    return;
  }
  if (n == 66 || n == 67) {
    [self copyValue:V[n == 66 ? @"timer" : @"elapsed"]];
    return;
  }
  if (n >= 68 && n <= 70) {
    NSInteger day = [cal ordinalityOfUnit:NSCalendarUnitDay inUnit:NSCalendarUnitYear forDate:date];
    [self flash:n == 68 ? [NSString stringWithFormat:@"Day %ld", day]
                : n == 69
                    ? [NSString stringWithFormat:@"%lu left", [cal rangeOfUnit:NSCalendarUnitDay
                                                                        inUnit:NSCalendarUnitYear
                                                                       forDate:date]
                                                                      .length -
                                                                  day]
                    : [NSString
                          stringWithFormat:@"Q%ld",
                                           1 + ([cal component:NSCalendarUnitMonth fromDate:date] - 1) / 3]];
    return;
  }
  if (n == 98) {
    NSArray *lines = [s componentsSeparatedByString:@"\n"];
    [self copyValue:lines[arc4random_uniform((unsigned)lines.count)]];
    return;
  }
  if (n == 100) {
    NSMutableString *map = [NSMutableString string];
    for (NSString *p in [PAGES allKeys])
      [map appendFormat:@"%@  %@\n", p, [PAGES[p] componentsJoinedByString:@" · "]];
    [self copyValue:map];
    return;
  }
  f.dateFormat = @"yyyy-MM-dd";
  NSString *ds = [f stringFromDate:date];
  [self copyValue:[ds stringByAppendingString:n == 80   ? @" Meeting\nAttendees\nDecisions\nActions\nOwners\n"
                                              : n == 95 ? @" • Daily notes\n"
                                                        : @"_"]];
}
- (NSString *)ask:(NSString *)title {
  [NSApp activateIgnoringOtherApps:YES];
  NSAlert *a = [NSAlert new];
  a.messageText = title;
  NSTextField *f = [[NSTextField alloc] initWithFrame:NSMakeRect(0, 0, 320, 28)];
  a.accessoryView = f;
  [a addButtonWithTitle:@"Add"];
  [a addButtonWithTitle:@"Cancel"];
  a.window.initialFirstResponder = f;
  return [a runModal] == NSAlertFirstButtonReturn ? f.stringValue : @"";
}
- (void)report:(NSString *)s title:(NSString *)title {
  NSAlert *a = [NSAlert new];
  a.messageText = title;
  a.informativeText = [s substringToIndex:MIN(s.length, 1200)] ?: @"";
  [NSApp activateIgnoringOtherApps:YES];
  [a runModal];
}
- (void)gitAction:(NSString *)u {
  if (!self.repo || EQ(@"selectRepo")) {
    NSOpenPanel *p = [NSOpenPanel openPanel];
    p.canChooseDirectories = YES;
    p.canChooseFiles = NO;
    [NSApp activateIgnoringOtherApps:YES];
    if ([p runModal] != NSModalResponseOK)
      return;
    self.repo = p.URL.path;
    if (EQ(@"selectRepo"))
      return;
  }
  NSDictionary *args = @{
    @"branch" : @[ @"branch", @"--show-current" ],
    @"status" : @[ @"status", @"--short" ],
    @"staged" : @[ @"diff", @"--cached", @"--stat" ],
    @"recentCommits" : @[ @"log", @"-12", @"--oneline" ],
    @"remote" : @[ @"rev-list", @"--left-right", @"--count", @"HEAD...@{upstream}" ],
    @"diffstat" : @[ @"diff", @"--stat" ],
    @"gitcopy" : @[ @"rev-parse", @"--short", @"HEAD" ]
  };
  NSString *folder = self.repo;
  dispatch_async(dispatch_get_global_queue(0, 0), ^{
    NSTask *t = [NSTask new];
    t.launchPath = @"/usr/bin/git";
    t.arguments = [@[ @"--no-pager", @"--no-optional-locks", @"-C", folder, @"-c", @"core.fsmonitor=false" ]
        arrayByAddingObjectsFromArray:args[u]];
    NSPipe *p = [NSPipe pipe];
    t.standardOutput = t.standardError = p;
    if (![t launchAndReturnError:nil]) {
      dispatch_async(dispatch_get_main_queue(), ^{
        [self flash:@"Git unavailable"];
      });
      return;
    }
    NSData *d = [p.fileHandleForReading readDataToEndOfFile];
    [t waitUntilExit];
    NSString *r = [[NSString alloc] initWithData:d encoding:4];
    dispatch_async(dispatch_get_main_queue(), ^{
      if (!t.terminationStatus && EQ(@"gitcopy"))
        [self copyValue:[r stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet]];
      else
        [self report:r.length ? r : @"No changes" title:A[u][@"label"]];
    });
  });
}
- (void)advanced:(NSString *)u {
  if (EQ(@"safe")) {
    [self go:@"Sound"];
    return;
  }
  if (EQ(@"relink")) {
    [self repairManually];
    return;
  }
  if ([PAGES[@"Git"] containsObject:u]) {
    [self gitAction:u];
    return;
  }
  if (EQ(@"smart")) {
    [self go:C[@"profiles"][self.front] ?: @"hub"];
    return;
  }
  if (EQ(@"stash")) {
    self.expiry = NUM("clipMinutes") ? now() + 60 * NUM("clipMinutes") : 0;
    self.savedClip = [NSPasteboard.generalPasteboard stringForType:NSPasteboardTypeString];
    [self flash:self.savedClip ? @"Kept in RAM" : @"No text"];
    return;
  }
  if (EQ(@"recall")) {
    [self copyValue:self.savedClip];
    return;
  }
  if (EQ(@"wipe")) {
    self.savedClip = nil;
    [self flash:@"Forgot clip"];
    return;
  }
  if ([PAGES[@"Checklist"] containsObject:u]) {
    if (EQ(@"taskAdd")) {
      NSString *s = [self ask:@"New local task"];
      if (s.length) {
        [self.tasks addObject:@{@"text" : s, @"flag" : @NO}];
        self.taskIndex = (int)self.tasks.count - 1;
      }
    }
    if (EQ(@"taskUndo") && self.completed) {
      [self.tasks addObject:self.completed];
      self.completed = nil;
      self.taskIndex = (int)self.tasks.count - 1;
    }
    int i = self.taskIndex;
    if (self.tasks.count) {
      NSDictionary *d = self.tasks[i];
      if (EQ(@"taskDone")) {
        self.completed = d;
        [self.tasks removeObjectAtIndex:i];
      }
      if (EQ(@"taskFlag"))
        self.tasks[i] = @{@"text" : d[@"text"], @"flag" : @(![d[@"flag"] boolValue])};
      if (EQ(@"taskNow"))
        [self report:d[@"text"] title:@"Task"];
      i += EQ(@"taskNext") ? 1 : EQ(@"taskBack") ? -1 : 0;
    }
    self.taskIndex = self.tasks.count ? (i + (int)self.tasks.count) % (int)self.tasks.count : 0;
    [[NSJSONSerialization dataWithJSONObject:self.tasks options:0
                                       error:nil] writeToFile:path(@"tasks.json") atomically:YES];
  } else if ([PAGES[@"Study"] containsObject:u]) {
    if (EQ(@"importCards")) {
      NSArray *lines = [[NSPasteboard.generalPasteboard stringForType:NSPasteboardTypeString]
          componentsSeparatedByString:@"\n"];
      NSMutableArray *deck = [NSMutableArray array];
      for (NSString *l in lines) {
        NSArray *q = [l componentsSeparatedByString:@"|"];
        if (q.count == 2)
          [deck addObject:q];
      }
      if (!deck.count) {
        [self flash:@"Copy Question | Answer lines"];
        return;
      }
      self.cards = deck;
      self.cardIndex = self.correct = self.attempts = 0;
      self.flipped = NO;
    }
    if (EQ(@"flip") || EQ(@"card"))
      self.flipped = !self.flipped;
    if (EQ(@"rightAnswer") || EQ(@"wrongAnswer")) {
      self.correct += EQ(@"rightAnswer");
      self.attempts++;
      self.cardIndex = (self.cardIndex + 1) % self.cards.count;
      self.flipped = NO;
    }
    if (EQ(@"mix")) {
      for (int j = (int)self.cards.count - 1; j > 0; j--)
        [self.cards exchangeObjectAtIndex:j withObjectAtIndex:arc4random_uniform(j + 1)];
      self.flipped = NO;
    }
    if (EQ(@"cardCount"))
      [self report:self.cards[self.cardIndex][self.flipped] title:@"Current card"];
  } else {
    [self utility:[A[u][@"value"] intValue]];
    return;
  }
  self.lastTick = 0;
  [self pulse];
}
