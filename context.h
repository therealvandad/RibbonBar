// Action ranking never includes document contents, field values, URLs or window titles.
// The model can only rank a bounded list. The executable mapping stays in the app.
static NSDictionary *rbChoices(void) {
  static NSDictionary *choices;
  static dispatch_once_t once;
  dispatch_once(&once, ^{
    choices = @{
      @"Copy" : @[ @"doc.on.doc", @"key", @"cc" ],
      @"Find" : @[ @"magnifyingglass", @"key", @"cf" ],
      @"Select all" : @[ @"selection.pin.in.out", @"key", @"ca" ],
      @"Next tab" : @[ @"arrow.right.to.line", @"key", @"cs]" ],
      @"Tabs" : @[ @"plus.square", @"key", @"ct" ],
      @"Address" : @[ @"link", @"key", @"cl" ],
      @"Zoom in" : @[ @"plus.magnifyingglass", @"key", @"c=" ],
      @"Quick Look" : @[ @"eye", @"key", @"space" ],
      @"Parent" : @[ @"arrow.up", @"key", @"cup" ],
      @"Words" : @[ @"text.cursor", @"tool", @"Words" ],
      @"Files" : @[ @"folder", @"tool", @"Files" ],
      @"Windows" : @[ @"macwindow", @"tool", @"Windows" ],
      @"Capture" : @[ @"viewfinder", @"tool", @"Capture" ],
      @"Ask AI" : @[ @"sparkles", @"tool", @"AI" ],
      @"Talk" : @[ @"mic", @"tool", @"Talk" ],
      @"Clipboard" : @[ @"clipboard", @"page", @"Clipboard" ],
      @"Focus" : @[ @"timer", @"page", @"Focus" ],
      @"Sound" : @[ @"waveform", @"page", @"Sound" ],
      @"Checklist" : @[ @"checklist", @"page", @"Checklist" ],
      @"Folders" : @[ @"folder", @"page", @"Folders" ],
      @"Timer" : @[ @"clock", @"page", @"Timers" ],
      @"System" : @[ @"cpu", @"page", @"System" ],
      @"Calendar" : @[ @"calendar", @"open", @"com.apple.iCal" ],
      @"Notes" : @[ @"note.text", @"open", @"com.apple.Notes" ],
      @"Downloads" : @[ @"arrow.down.circle", @"downloads", @"" ],
      @"Previous" : @[ @"backward.fill", @"media", @0 ],
      @"Next" : @[ @"forward.fill", @"media", @2 ],
      @"Mute" : @[ @"speaker.slash.fill", @"media", @5 ],
      @"Calculator" : @[ @"plus.forwardslash.minus", @"open", @"com.apple.calculator" ]
    };
  });
  return choices;
}
static NSString *rbRole(pid_t pid) {
  id app = CFBridgingRelease(AXUIElementCreateApplication(pid));
  AXUIElementSetMessagingTimeout((__bridge AXUIElementRef)app, .09);
  id el = rbAttr(app, @"AXFocusedUIElement");
  if (!el)
    return @"app";
  NSString *role = rbAttr(el, @"AXRole");
  NSString *sub = rbAttr(el, @"AXSubrole");
  if ([sub isEqual:@"AXSecureTextField"] || [role isEqual:@"AXSecureTextField"] ||
      [rbAttr(el, @"AXProtectedContent") boolValue])
    return @"secure";
  id range = rbAttr(el, @"AXSelectedTextRange");
  CFRange selected = {0, 0};
  if (range && CFGetTypeID((__bridge CFTypeRef)range) == AXValueGetTypeID() &&
      AXValueGetValue((__bridge AXValueRef)range, kAXValueCFRangeType, &selected) && selected.length > 0)
    return @"selection";
  if ([@[ @"AXTextField", @"AXTextArea", @"AXComboBox", @"AXSearchField" ] containsObject:role ?: @""])
    return @"typing";
  if ([@[ @"AXTable", @"AXOutline", @"AXList", @"AXBrowser" ] containsObject:role ?: @""])
    return @"list";
  if ([role isEqual:@"AXWebArea"])
    return @"web";
  if ([role isEqual:@"AXSheet"] || [role isEqual:@"AXDialog"])
    return @"dialog";
  return @"app";
}
static BOOL rbNoProse(NSString *bundle, NSDictionary *prefs) {
  if (!rbCode(bundle))
    return NO;
  if ([prefs[@"quietCode"] boolValue])
    return YES;
  // Shell prompts always stay outside of automatic text replacement.
  for (NSString *part in @[ @"terminal", @"iterm", @"wezterm", @"ghostty", @"alacritty", @"warp-stable" ])
    if ([bundle.lowercaseString containsString:part])
      return YES;
  return NO;
}
static NSArray *rbCandidates(NSString *bundle, NSString *role, BOOL trusted, BOOL clipboard,
                             NSDictionary *prefs) {
  if ([role isEqual:@"secure"] || [role isEqual:@"dialog"])
    return @[];
  if ([role isEqual:@"selection"] && ![prefs[@"selectionTools"] boolValue])
    role = @"app";
  NSMutableOrderedSet *keys = [NSMutableOrderedSet orderedSet];
  NSString *bid = bundle.lowercaseString;
  BOOL text = [role isEqual:@"typing"] || [role isEqual:@"selection"];
  BOOL browser = [bid containsString:@"safari"] || [bid containsString:@"chrome"] ||
                 [bid containsString:@"firefox"] || [bid containsString:@"brave"] ||
                 [bid hasPrefix:@"com.microsoft.edgemac"] || [bid isEqual:@"company.thebrowser.browser"];
  BOOL shell = [bid containsString:@"terminal"] || [bid containsString:@"iterm"];
  BOOL code = rbCode(bid) && [prefs[@"quietCode"] boolValue];
  if (trusted && [role isEqual:@"selection"] && [prefs[@"selectionTools"] boolValue])
    [keys addObjectsFromArray:@[ @"Copy", @"Find" ]];
  if (trusted && code)
    [keys addObjectsFromArray:@[ @"Find", @"Next tab" ]];
  if (trusted && !shell && !code && [role isEqual:@"selection"])
    [keys addObjectsFromArray:@[ @"Copy", @"Find", @"Words" ]];
  if (clipboard)
    [keys addObject:@"Clipboard"];
  if (trusted && text && !shell && !code)
    [keys addObjectsFromArray:@[ @"Words", @"Select all", @"Find" ]];
  if ([bid isEqual:@"com.apple.finder"]) {
    [keys addObjectsFromArray:@[ @"Files", @"Folders", @"Downloads" ]];
    if (trusted && !text)
      [keys addObjectsFromArray:@[ @"Quick Look", @"Parent" ]];
  } else if (browser) {
    if (trusted && !text)
      [keys addObjectsFromArray:@[ @"Find", @"Address", @"Tabs", @"Zoom in" ]];
    [keys addObjectsFromArray:@[ @"Downloads", @"Capture", @"Notes" ]];
  } else if ([bid containsString:@"music"] || [bid containsString:@"spotify"] ||
             [bid containsString:@"vlc"] || [bid containsString:@"quicktime"]) {
    [keys addObjectsFromArray:@[ @"Previous", @"Next", @"Sound", @"Mute" ]];
  } else if ([bid isEqual:@"us.zoom.xos"] || [bid containsString:@"teams"] ||
             [bid containsString:@"facetime"]) {
    if (trusted && [bid isEqual:@"us.zoom.xos"] && !text)
      [keys addObject:@"Talk"];
    [keys addObjectsFromArray:@[ @"Sound", @"Notes", @"Timer", @"Calendar" ]];
  } else if ([bid containsString:@"mail"] || [bid containsString:@"outlook"]) {
    [keys addObjectsFromArray:@[ @"Calendar", @"Checklist", @"Notes" ]];
  } else if ([bid containsString:@"excel"] || [bid containsString:@"numbers"]) {
    [keys addObjectsFromArray:@[ @"Calculator", @"Clipboard" ]];
  } else if ([bid containsString:@"preview"] || [bid containsString:@"photos"]) {
    [keys addObjectsFromArray:@[ @"Capture", @"Files" ]];
    if (trusted && !text)
      [keys addObject:@"Zoom in"];
  } else if (code || shell || [bid containsString:@"xcode"] || [bid containsString:@"vscode"]) {
    [keys addObjectsFromArray:@[ @"System", @"Focus", @"Checklist" ]];
  } else if (text || [bid containsString:@"notes"] || [bid containsString:@"textedit"] ||
             [bid containsString:@"pages"]) {
    [keys addObjectsFromArray:@[ @"Clipboard", @"Focus", @"Checklist" ]];
  }
  if ([role isEqual:@"list"] && keys.count < 2)
    [keys addObjectsFromArray:@[ @"Checklist", @"Folders" ]];
  if ([prefs[@"taskFirst"] boolValue] && keys.count >= 2) {
    NSUInteger enabled = 0;
    for (NSString *name in keys) {
      NSArray *spec = rbChoices()[name];
      if (![prefs[@"hiddenSuggestions"] containsObject:name] &&
          (![spec[1] isEqual:@"tool"] || [prefs[@"tools"] containsObject:spec[2]]))
        enabled++;
    }
    if (enabled >= 2) {
      if (trusted)
        [keys addObject:@"Windows"];
      if ([role isEqual:@"selection"])
        [keys addObject:@"Ask AI"];
    } else
      [keys addObjectsFromArray:@[ @"Capture", @"Focus", @"Checklist", @"Timer" ]];
  } else {
    if (trusted && !shell)
      [keys addObject:@"Find"];
    if (trusted)
      [keys addObject:@"Windows"];
    [keys addObjectsFromArray:@[
      @"Ask AI", @"Capture", @"Focus", @"Notes", @"Checklist", @"Timer", @"Folders", @"Calculator"
    ]];
  }
  NSMutableArray *result = [NSMutableArray array];
  for (NSString *name in keys) {
    NSArray *spec = rbChoices()[name];
    if (!spec || [prefs[@"hiddenSuggestions"] containsObject:name])
      continue;
    if ([spec[1] isEqual:@"tool"] && ![prefs[@"tools"] containsObject:spec[2]])
      continue;
    if ([name isEqual:@"Ask AI"] && ![prefs[@"ai"] boolValue])
      continue;
    [result addObject:name];
    if (result.count == 10)
      break;
  }
  return result;
}
static NSArray *rbPair(NSString *raw, NSArray *choices) {
  NSArray *parts = [[raw stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet]
      componentsSeparatedByString:@" "];
  if (parts.count != 2)
    return nil;
  NSMutableArray *chosen = [NSMutableArray array];
  for (NSString *s in parts) {
    NSInteger n = s.integerValue;
    if (n < 0 || n >= choices.count || ![[NSString stringWithFormat:@"%ld", (long)n] isEqual:s] ||
        [chosen containsObject:choices[n]])
      return nil;
    [chosen addObject:choices[n]];
  }
  return chosen;
}
static NSArray *rbRank(NSString *path, NSString *prompt, NSArray *choices) {
  NSTask *job = [NSTask new];
  job.launchPath = path;
  job.arguments = @[ @"--rank" ];
  NSPipe *input = [NSPipe pipe], *output = [NSPipe pipe];
  job.standardInput = input;
  job.standardOutput = output;
  job.standardError = NSFileHandle.fileHandleWithNullDevice;
  if (![job launchAndReturnError:nil])
    return nil;
  [input.fileHandleForWriting writeData:[prompt dataUsingEncoding:4] error:nil];
  [input.fileHandleForWriting closeFile];
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 15 * NSEC_PER_SEC), dispatch_get_global_queue(0, 0), ^{
    if (job.running)
      [job terminate];
  });
  NSData *data = output.fileHandleForReading.readDataToEndOfFile;
  [job waitUntilExit];
  if (job.terminationStatus)
    return nil;
  return rbPair([[NSString alloc] initWithData:data encoding:4], choices);
}

// Unknown app plus no specific activity or learned preference is weak evidence for a second control.
// The model returns indices, never confidence scores.
static BOOL rbWeakPair(NSArray *choices, NSString *role, BOOL recent, NSDictionary *counts) {
  if (recent || ![role isEqual:@"app"] || choices.count < 2)
    return NO;
  NSSet *generic = [NSSet setWithArray:@[
    @"Find", @"Windows", @"Ask AI", @"Capture", @"Focus", @"Notes", @"Checklist", @"Timer", @"Folders",
    @"Calculator"
  ]];
  for (NSString *action in choices)
    if (![generic containsObject:action] || [counts[action] integerValue] >= 2)
      return NO;
  return YES;
}
static BOOL rbReadyToRank(double current, double stableSince, double switched, double wait) {
  return current - MAX(stableSince, switched) >= MAX(.25, wait);
}
