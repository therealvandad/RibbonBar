- (void)syncLevel:(BOOL)light value:(double)v {
  if (level(light, YES, MAX(light ? .04 : 0, MIN(1, v))) < 0)
    [self flash:@"Device unavailable"];
}
- (void)deviceActions:(NSString *)u {
  if (EQ(@"outputs")) {
    self.devices = audioList(NO);
    [self go:@"Output"];
    return;
  }
  if ([u hasPrefix:@"device"]) {
    NSUInteger i = [[u substringFromIndex:6] intValue];
    if (i >= self.devices.count)
      return;
    AudioDeviceID dev = [self.devices[i][@"id"] unsignedIntValue];
    AudioObjectPropertyAddress addr = {kAudioHardwarePropertyDefaultOutputDevice,
                                       kAudioObjectPropertyScopeGlobal, 0};
    if (AudioObjectSetPropertyData(1, &addr, 0, NULL, sizeof(dev), &dev))
      [self flash:@"Unable to switch"];
    else
      [self go:@"Devices"];
    return;
  }
  if (EQ(@"screenList")) {
    self.screens = NSScreen.screens;
    [self go:@"Displays"];
    return;
  }
  if ([u hasPrefix:@"screen"]) {
    NSUInteger i = [[u substringFromIndex:6] intValue];
    if (i >= self.screens.count)
      return;
    [self studioOpen];
    NSScreen *display = self.screens[i];
    NSRect f = display.visibleFrame;
    [self.studio setFrameOrigin:NSMakePoint(NSMidX(f) - self.studio.frame.size.width / 2,
                                            NSMidY(f) - self.studio.frame.size.height / 2)];
    return;
  }
  if (EQ(@"accessories")) {
    NSString *s = accessoryLevels(100, NO);
    [self report:s.length ? s : @"No accessories reporting a battery percentage." title:@"Accessory power"];
    return;
  }
  if (EQ(@"microphone")) {
    [self flash:soundDevice(YES)[@"name"] ?: @"No microphone"];
    return;
  }
  if (EQ(@"saveLevel")) {
    NSString *uid = soundDevice(NO)[@"key"];
    float z = level(NO, NO, 0);
    if (uid && z >= 0) {
      [DB setDouble:z forKey:[@"output." stringByAppendingString:uid]];
      [self flash:@"Volume saved"];
    } else
      [self flash:@"No volume control"];
    return;
  }
  if (EQ(@"quietNow")) {
    if (self.undoAudio) {
      [self restoreAudio];
      return;
    }
    self.oldAudio = level(NO, NO, 0);
    if (self.oldAudio < 0)
      return;
    self.originalUID = soundDevice(NO)[@"key"];
    self.undoAudio = now() + NUM("quietMin") * 60;
    [self syncLevel:NO value:MIN(self.oldAudio, NUM("quiet") / 100)];
    return;
  }
  if (EQ(@"lightRead")) {
    if (self.undoLight) {
      [self syncLevel:YES value:self.oldLight];
      self.undoLight = 0;
      return;
    }
    self.oldLight = level(YES, NO, 0);
    if (self.oldLight < 0)
      return;
    self.undoLight = now() + NUM("readingMin") * 60;
    [self syncLevel:YES value:NUM("readingLight") / 100];
    return;
  }
  if (EQ(@"lightHome") || EQ(@"lightTravel")) {
    self.undoLight = 0;
    [self syncLevel:YES value:(EQ(@"lightHome") ? NUM("homeLight") : NUM("travelLight")) / 100];
  }
}
- (void)restoreAudio {
  if ([self.originalUID isEqual:soundDevice(NO)[@"key"]])
    [self syncLevel:NO value:self.oldAudio];
  self.undoAudio = 0;
}
- (void)scheduleActions:(NSString *)u {
  if (EQ(@"startScale")) {
    self.deadline = now() + self.scale * 60;
    self.started = now();
    [self go:@"Focus"];
  }
  if (EQ(@"moreTime")) {
    if (self.deadline)
      self.deadline += 60;
    else
      self.remaining += 60;
  }
  if (EQ(@"addClock")) {
    if (self.timers.count >= 4) {
      [self flash:@"Four timers active"];
      return;
    }
    [self.timers addObject:@(now() + self.scale * 60)];
    [self go:@"Countdowns"];
  }
  if (EQ(@"queue"))
    [self go:@"Countdowns"];
  else if ([u hasPrefix:@"queue"]) {
    NSInteger i = [[u substringFromIndex:5] intValue];
    if (i < self.timers.count)
      [self.timers removeObjectAtIndex:i];
  }
  if (EQ(@"series")) {
    [self.intervals removeAllObjects];
    for (NSString *n in [PREF[@"series"] componentsSeparatedByString:@","])
      if (n.doubleValue > 0 && n.doubleValue <= 1440)
        [self.intervals addObject:@(n.doubleValue * 60)];
    if (self.intervals.count) {
      self.started = now();
      self.deadline = self.started + [self.intervals.firstObject doubleValue];
      [self.intervals removeObjectAtIndex:0];
      [self go:@"Focus"];
    }
  }
  if (EQ(@"timezone"))
    [self go:@"Clocks"];
  if (EQ(@"pinTask")) {
    if (!self.tasks.count) {
      [self go:@"Checklist"];
      return;
    }
    self.runtime[@"task"] = self.tasks[self.taskIndex];
    [self go:@"Home"];
  }
  if (EQ(@"nextEvent") || EQ(@"joinEvent")) {
    if (EQ(@"joinEvent") && self.agendaLink && [self.runtime[@"meeting"] timeIntervalSinceNow] <= 300) {
      NSURL *url = [NSURL URLWithString:self.agendaLink];
      if ([self approve:@"Open meeting link?" text:url.absoluteString button:@"Open"])
        [NSWorkspace.sharedWorkspace openURL:url];
      return;
    }
    [self calendarRead];
  }
}
- (void)calendarRead {
  if (!self.events)
    self.events = [EKEventStore new];
  void (^done)(BOOL, NSError *) = ^(BOOL ok, NSError *error) {
    dispatch_async(dispatch_get_main_queue(), ^{
      if (!ok) {
        [self flash:@"Calendar access unavailable"];
        return;
      }
      NSDate *date = NSDate.date, *end = [date dateByAddingTimeInterval:86400];
      NSDate *cursor = date;
      NSString *free = nil;
      self.agendaLink = nil;
      [self.runtime removeObjectForKey:@"meeting"];
      NSArray *slots =
          [[self.events eventsMatchingPredicate:[self.events predicateForEventsWithStartDate:date
                                                                                     endDate:end
                                                                                   calendars:nil]]
              sortedArrayUsingComparator:^NSComparisonResult(EKEvent *a, EKEvent *b) {
                return [a.startDate compare:b.startDate];
              }];
      for (EKEvent *e in slots) {
        if (e.isAllDay || e.availability == EKEventAvailabilityFree || e.status == EKEventStatusCanceled)
          continue;
        if (!self.agendaLink && [e.URL.scheme.lowercaseString isEqual:@"https"]) {
          self.agendaLink = e.URL.absoluteString;
          self.runtime[@"meeting"] = e.startDate;
          self.runtime[@"meetingEnd"] = e.endDate;
        }
        if (!free && [e.startDate timeIntervalSinceDate:cursor] >= 60)
          free =
              [NSString stringWithFormat:@"%@ – %@",
                                         [NSDateFormatter localizedStringFromDate:cursor
                                                                        dateStyle:NSDateFormatterShortStyle
                                                                        timeStyle:NSDateFormatterShortStyle],
                                         [NSDateFormatter localizedStringFromDate:e.startDate
                                                                        dateStyle:NSDateFormatterShortStyle
                                                                        timeStyle:NSDateFormatterShortStyle]];
        cursor = [cursor laterDate:e.endDate];
      }
      if (!free)
        free = [cursor compare:end] == NSOrderedAscending
                   ? [NSString
                         stringWithFormat:@"From %@",
                                          [NSDateFormatter localizedStringFromDate:cursor
                                                                         dateStyle:NSDateFormatterShortStyle
                                                                         timeStyle:NSDateFormatterShortStyle]]
                   : @"No interval in the next 24 hours";
      [self report:free title:@"Next free time · all accessible calendars"];
    });
  };
  if (@available(macOS 14, *))
    [self.events requestFullAccessToEventsWithCompletion:done];
  else
    [self.events requestAccessToEntityType:EKEntityTypeEvent completion:done];
}
- (void)toolTick {
  double t = now();
  if (self.expiry && t >= self.expiry) {
    self.savedClip = nil;
    self.expiry = 0;
  }
  if (self.undoAudio && t >= self.undoAudio)
    [self restoreAudio];
  if (self.undoLight && t >= self.undoLight) {
    [self syncLevel:YES value:self.oldLight];
    self.undoLight = 0;
  }
  if (self.runtime[@"task"] && ![self.tasks containsObject:self.runtime[@"task"]]) {
    [self.runtime removeObjectForKey:@"task"];
    [self render];
    return;
  }
  V[@"quietNow"] = self.undoAudio ? @"Restore" : @"Quiet";
  V[@"lightRead"] = self.undoLight ? @"Restore" : @"Read";
  if ([self.page isEqual:@"Devices"] || [PAGES[self.page] containsObject:@"batteryRange"] ||
      [PAGES[self.page] containsObject:@"microphone"]) {
    V[@"microphone"] = soundDevice(YES) ? @"✓ Mic" : @"× Mic";
    V[@"batteryRange"] = estimate(IOPSGetTimeRemainingEstimate());
  }
  if ([self.page isEqual:@"Output"])
    for (int i = 0; i < 8; i++)
      V[[NSString stringWithFormat:@"device%d", i]] =
          i < self.devices.count ? self.devices[i][@"name"] : @"—";
  if ([self.page isEqual:@"Displays"])
    for (int i = 0; i < 6; i++)
      V[[NSString stringWithFormat:@"screen%d", i]] =
          i < self.screens.count ? [self.screens[i] localizedName] : @"—";
  if (OPT("perDevice") && t - [self.runtime[@"audioTime"] doubleValue] > 3) {
    self.runtime[@"audioTime"] = @(t);
    NSString *uid = soundDevice(NO)[@"key"];
    if (uid && ![uid isEqual:self.activeUID]) {
      self.activeUID = uid;
      NSNumber *z = [DB objectForKey:[@"output." stringByAppendingString:uid]];
      if (z)
        [self syncLevel:NO value:z.doubleValue];
    }
  }
  if (OPT("accessory") && t - [self.runtime[@"checkAccessory"] doubleValue] > 600) {
    self.runtime[@"checkAccessory"] = @(t);
    NSString *warning = accessoryLevels((int)NUM("warning"), YES);
    if (warning.length)
      [self flash:warning];
  }
  if ([self.page isEqual:@"Selection"] || [PAGES[self.page] containsObject:@"language"])
    V[@"language"] = inputLanguage(NO);
  if ([self.page isEqual:@"Clocks"] || [PAGES[self.page] containsObject:@"zoneA"] ||
      [PAGES[self.page] containsObject:@"zoneB"]) {
    V[@"zoneA"] = zoneClock(PREF[@"zones"][0], self.zoneOffset);
    V[@"zoneB"] = zoneClock(PREF[@"zones"][1], self.zoneOffset);
  }
  if ([self.runtime[@"meetingEnd"] timeIntervalSinceNow] < 0) {
    self.agendaLink = nil;
    [self.runtime removeObjectForKey:@"meeting"];
  }
  double wait = [self.runtime[@"meeting"] timeIntervalSinceNow];
  V[@"joinEvent"] = !self.agendaLink ? @"Meeting" : wait <= 300 ? @"Join ↗" : duration(wait);
  for (int i = (int)self.timers.count - 1; i >= 0; i--)
    if ([self.timers[i] doubleValue] <= t) {
      [self.timers removeObjectAtIndex:i];
      [self ring];
    }
  for (int i = 0; i < 4; i++)
    V[[NSString stringWithFormat:@"queue%d", i]] =
        i < self.timers.count ? duration(ceil([self.timers[i] doubleValue] - t)) : @"—";
  if (self.deadline && self.started == 0)
    self.started = t;
  if (!self.deadline)
    self.started = 0;
  self.progress.hidden = !self.deadline;
  self.progress.frame =
      NSMakeRect(0, 0, 994 * MIN(1, MAX(0, (self.deadline - t) / MAX(1, self.deadline - self.started))), 2);
  if (self.player) {
    double p = CMTimeGetSeconds(self.player.currentTime);
    if (self.looping && p >= self.mediaB)
      [self seekTo:self.mediaA];
    V[@"localPlay"] = self.player.rate ? @"Pause" : @"Play";
  }
  if (self.mirror.visible)
    [self refreshMirror];
  if (!self.safeMode && !self.pausedAutomation && [PREF[@"schedule"] length]) {
    NSDateFormatter *f = [NSDateFormatter new];
    f.dateFormat = @"HH:mm";
    NSString *hh = [f stringFromDate:NSDate.date];
    if (![hh isEqual:self.runtime[@"hh"]]) {
      self.runtime[@"hh"] = hh;
      for (NSString *line in [PREF[@"schedule"] componentsSeparatedByString:@","]) {
        NSArray *pair = [line componentsSeparatedByString:@"="];
        if (pair.count == 2 && [hh isEqual:pair[0]] && PAGES[pair[1]])
          [self go:pair[1]];
      }
    }
  }
}
- (void)ring {
  BOOL inCall =
      [@[ @"us.zoom.xos", @"com.apple.FaceTime", @"com.microsoft.teams2" ] containsObject:self.front ?: @""];
  if (OPT("callSilent")) {
    AudioObjectPropertyAddress addr = {kAudioDevicePropertyDeviceIsRunningSomewhere,
                                       kAudioObjectPropertyScopeGlobal, 0};
    UInt32 active = 0, bytes = sizeof(active);
    AudioDeviceID device = [soundDevice(YES)[@"id"] unsignedIntValue];
    if (device && !AudioObjectGetPropertyData(device, &addr, 0, NULL, &bytes, &active) && active)
      inCall = YES;
  }
  if (!OPT("silent") && !(inCall && OPT("callSilent")))
    NSBeep();
  [self flash:@"Timer finished"];
}
- (void)displayChanged:(NSNotification *)n {
  if (self.safeMode || self.pausedAutomation || ![PREF[@"displayName"] length])
    return;
  for (NSScreen *s in NSScreen.screens)
    if ([s.localizedName localizedCaseInsensitiveContainsString:PREF[@"displayName"]] &&
        PAGES[PREF[@"displayPage"]]) {
      [self go:PREF[@"displayPage"]];
      return;
    }
}
