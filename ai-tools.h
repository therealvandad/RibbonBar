// The AI row is local. It never simulates a keystroke or submits a chat.
// App changes may be deferred until a finger lifts. Never apply the old row to the new app.
- (BOOL)acceptAIActionForPID:(pid_t)pid {
  if (!ON("ai") || R[@"privateMode"] || self.resting || self.lockUntil)
    return NO;
  if (pid <= 0 || R[@"deferredActivation"] ||
      NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier != pid) {
    [self baseStrip];
    return NO;
  }
  return YES;
}
- (void)aiTemplatePicker:(NSUInteger)offset {
  if (!ON("ai") || [R[@"privateMode"] boolValue])
    return;
  NSDictionary *prompts = OPTIONS[@"prompts"];
  NSMutableArray *names = [NSMutableArray array];
  for (NSString *name in [prompts.allKeys sortedArrayUsingSelector:@selector(localizedStandardCompare:)])
    if ([prompts[name] length])
      [names addObject:name];
  if (!names.count) {
    [self message:@"Add prompts in Behavior"];
    return;
  }
  if (offset >= names.count)
    offset = 0;
  NSArray *page = [names subarrayWithRange:NSMakeRange(offset, MIN(5, names.count - offset))];
  NSMutableArray *items = [NSMutableArray arrayWithObject:@"AI tools"];
  for (NSString *name in page)
    [items addObject:@{@"t" : [@"Copy " stringByAppendingString:name], @"w" : @1.25}];
  if (names.count > page.count)
    [items addObject:@"More"];
  pid_t target = NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier;
  RBWeak;
  [self strip:@"AI templates"
        items:items
      handler:^(NSInteger i, double x, NSInteger phase) {
        RBStrong;
        if (phase != 2 || ![s acceptAIActionForPID:target])
          return;
        if (i == 0) {
          [s aiToolbar];
          return;
        }
        if (i > page.count) {
          [s aiTemplatePicker:offset + page.count];
          return;
        }
        [s copyValue:prompts[page[i - 1]]];
        [s aiToolbar];
      }];
}
- (void)aiReviewSelection:(NSString *)task forPID:(pid_t)expected {
  if (!ON("ai") || [R[@"privateMode"] boolValue] || self.resting || self.lockUntil)
    return;
  if (R[@"model"]) {
    [self message:@"Finish the current local request first"];
    return;
  }
  if (!AXIsProcessTrusted()) {
    [self message:@"Enable Accessibility, or enter text in Ask on this Mac"];
    return;
  }
  NSRunningApplication *app = NSWorkspace.sharedWorkspace.frontmostApplication;
  pid_t pid = app.processIdentifier;
  if (pid <= 0 || pid != expected || pid == NSProcessInfo.processInfo.processIdentifier ||
      [OPTIONS[@"excludedApps"] containsObject:app.bundleIdentifier ?: @""]) {
    [self message:@"Select text in an allowed app"];
    return;
  }
  id ax = CFBridgingRelease(AXUIElementCreateApplication(pid));
  AXUIElementSetMessagingTimeout((__bridge AXUIElementRef)ax, .1);
  id field = rbAttr(ax, @"AXFocusedUIElement");
  NSString *role = rbAttr(field, @"AXRole"), *sub = rbAttr(field, @"AXSubrole");
  if (!field || !role || [role isEqual:@"AXSecureTextField"] || [sub isEqual:@"AXSecureTextField"] ||
      [rbAttr(field, @"AXProtectedContent") boolValue]) {
    [self message:@"Selection unavailable in this field"];
    return;
  }
  id range = rbAttr(field, @"AXSelectedTextRange");
  CFRange selected;
  if (!range || CFGetTypeID((__bridge CFTypeRef)range) != AXValueGetTypeID() ||
      !AXValueGetValue((__bridge AXValueRef)range, kAXValueCFRangeType, &selected) || selected.location < 0 ||
      selected.length < 1 || selected.length > 4300) {
    [self message:@"Select 1–4,300 characters in a supported field"];
    return;
  }
  if (![field isEqual:rbAttr(ax, @"AXFocusedUIElement")] || !rbRangeMatches(field, selected) ||
      NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier != pid)
    return;
  NSString *text = rbAttr(field, @"AXSelectedText");
  if (![text isKindOfClass:NSString.class] || text.length != selected.length ||
      !rbRangeMatches(field, selected) || ![field isEqual:rbAttr(ax, @"AXFocusedUIElement")] ||
      NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier != pid) {
    [self message:@"Check the selection and try again"];
    return;
  }
  // Pass the selection to an editable review screen. Never invoke the model here.
  R[@"aiReview"] = @{@"text" : text, @"task" : task};
  [self work:@"AI"];
}
- (void)aiSelection {
  [self aiReviewSelection:@"Summarize"
                   forPID:NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier];
}
- (void)aiToolbar {
  if (!ON("ai")) {
    [self message:@"Enable local AI in Behavior"];
    return;
  }
  if ([R[@"privateMode"] boolValue] || self.resting || self.lockUntil)
    return;
  NSMutableArray *items = [NSMutableArray arrayWithObjects:@"Ask locally", @"Copy prompt", nil];
  NSMutableArray *tasks = [NSMutableArray array];
  for (NSString *key in @[ @"Rewrite", @"Summarize", @"Translate", @"Explain" ]) {
    if (![OPTIONS[@"prompts"][key] length])
      continue;
    [tasks addObject:key];
    [items addObject:@{
      @"t" : key,
      @"alt" : [key stringByAppendingString:@" selection in local review"],
      @"color" : @"9EE6D9"
    }];
  }
  pid_t target = NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier;
  RBWeak;
  [self strip:@"AI toolbar"
        items:items
      handler:^(NSInteger i, double x, NSInteger phase) {
        RBStrong;
        if (phase != 2 || ![s acceptAIActionForPID:target])
          return;
        if (i == 0) {
          [s askMenu];
          return;
        }
        if (i == 1) {
          [s aiTemplatePicker:0];
          return;
        }
        [s aiReviewSelection:tasks[i - 2] forPID:target];
      }];
}
