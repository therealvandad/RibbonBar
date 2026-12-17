// Page accents stay consistent in the index, inside a page and on its sliders.
static NSColor *pageTone(NSString *name) {
  static NSDictionary *palette;
  static dispatch_once_t once;
  dispatch_once(&once, ^{
    NSMutableDictionary *map = [NSMutableDictionary dictionary];
    NSDictionary *groups = @{
      @"8CD7FF" : @"Finder|Windows|Folders|Launch|File tools|Mail|Terminal|Git|Data|Network|Mac|System",
      @"FFCB82" : @"Focus|Timers|Time|Calendar|Schedule|Clocks|Countdowns|Checklist|Study|Power",
      @"C3B1FF" : @"Sound|Playback|Music lab|Rhythm|Markers|Output|Play|Flow|Sliders",
      @"FFAFBD" : @"Capture|Create|Photos|Displays|Privacy|Recovery|Restore|Test strip",
      @"8DE1CC" : @"Write|Reading|Clipboard|Selection|Words|Farsi|Persian|Snippets|Prompts"
    };
    for (NSString *hex in groups)
      for (NSString *page in [groups[hex] componentsSeparatedByString:@"|"])
        map[page] = rgb(hex);
    palette = map;
  });
  return palette[name] ?: rgb(@"A9C6FF");
}
static NSString *symbolForKey(NSString *key) {
  static NSDictionary *symbols;
  static dispatch_once_t once;
  dispatch_once(&once, ^{
    symbols = @{
      @"Capture.Area" : @"viewfinder",
      @"Capture.Screen" : @"display",
      @"Capture.Record" : @"record.circle",
      @"Capture.Copy area" : @"square.dashed",
      @"Capture.Copy all" : @"doc.on.doc",
      @"Windows.Minimize" : @"minus.rectangle",
      @"Windows.Full screen" : @"arrow.up.left.and.arrow.down.right",
      @"Windows.Desktop" : @"desktopcomputer",
      @"Windows.Cycle" : @"arrow.triangle.2.circlepath",
      @"Windows.Dock" : @"dock.rectangle",
      @"Windows.Spotlight" : @"magnifyingglass",
      @"Finder.Window" : @"macwindow",
      @"Finder.Folder" : @"folder.badge.plus",
      @"Finder.Parent" : @"arrow.up",
      @"Finder.Preview" : @"eye",
      @"Finder.Open" : @"arrow.up.right",
      @"Finder.Hidden" : @"eye.slash",
      @"Write.Undo" : @"arrow.uturn.backward",
      @"Write.Redo" : @"arrow.uturn.forward",
      @"Write.Bold" : @"bold",
      @"Write.Italic" : @"italic",
      @"Write.Underline" : @"underline",
      @"Write.Copy" : @"doc.on.doc",
      @"Write.Print" : @"printer",
      @"Write.Find" : @"magnifyingglass",
      @"Mail.Compose" : @"square.and.pencil",
      @"Mail.Reply" : @"arrowshape.turn.up.left",
      @"Mail.Forward" : @"arrowshape.turn.up.right",
      @"Mail.Flag" : @"flag",
      @"taskDone" : @"checkmark.circle",
      @"taskUndo" : @"arrow.uturn.backward",
      @"taskFlag" : @"flag",
      @"start" : @"timer",
      @"short" : @"cup.and.saucer",
      @"long" : @"moon",
      @"reset" : @"arrow.counterclockwise",
      @"watch" : @"stopwatch",
      @"openTrack" : @"folder",
      @"mark" : @"bookmark",
      @"jumpMark" : @"forward.end",
      @"cpu" : @"cpu",
      @"ram" : @"memorychip",
      @"disk" : @"internaldrive",
      @"uptime" : @"clock",
      @"@Capture" : @"viewfinder",
      @"@Focus" : @"timer",
      @"@Windows" : @"macwindow",
      @"@Launch" : @"square.grid.2x2",
      @"@Calendar" : @"calendar",
      @"@Clocks" : @"clock",
      @"@Checklist" : @"checklist",
      @"@Sound" : @"waveform",
      @"@Clipboard" : @"clipboard",
      @"@Settings" : @"gearshape",
      @"@Network" : @"wifi",
      @"@Write" : @"pencil",
      @"@Power" : @"bolt",
      @"@Files" : @"folder",
      @"@Timers" : @"stopwatch",
      @"@Playback" : @"play.fill",
      @"@Mail" : @"envelope",
      @"@Privacy" : @"lock",
      @"@Photos" : @"photo",
      @"@Terminal" : @"terminal"
    };
  });
  return symbols[key];
}
static void stylePageKey(Tile *b, NSDictionary *a, NSString *page, BOOL quick, NSInteger current,
                         NSInteger total, BOOL contrast) {
  NSString *u = b.uid;
  BOOL index = [page isEqual:@"hub"], link = [a[@"kind"] isEqual:@"page"];
  NSColor *tone = pageTone(link ? a[@"value"] : page);
  CGFloat width = b.bounds.size.width;
  if (b.effect || a[@"hex"] || [a[@"kind"] isEqual:@"app"] || [a[@"kind"] isEqual:@"recent"])
    return;
  b.cell.lineBreakMode = NSLineBreakByTruncatingTail;
  if ([u isEqual:@"home"]) {
    NSString *name = index ? (quick ? @"Tools" : @"All pages") : page;
    b.title = [@"  " stringByAppendingString:name];
    b.imagePosition = NSImageLeft;
    b.contentTintColor = tone;
    b.font = [NSFont systemFontOfSize:12 weight:NSFontWeightSemibold];
    b.accessibilityLabel = [name stringByAppendingString:@", return Home"];
    if (width < 66)
      b.imagePosition = NSImageOnly;
    return;
  }
  if ([u isEqual:@"edit"] || [u isEqual:@"hub"] || [u isEqual:@"back"] || [u isEqual:@"next"]) {
    b.contentTintColor = [u isEqual:@"edit"] ? rgb(@"A5B2C4") : tone;
    if ([u isEqual:@"next"] && !quick && total > 1) {
      b.title = [NSString stringWithFormat:@"%ld/%ld ", (long)current, (long)total];
      b.font = [NSFont monospacedDigitSystemFontOfSize:11 weight:NSFontWeightMedium];
      b.imagePosition = width > 43 ? NSImageRight : NSImageOnly;
      b.accessibilityLabel = [@"Next, " stringByAppendingString:b.title];
    }
    return;
  }
  BOOL primary = [@[ @"m1", @"localPlay", @"start", @"taskDone", @"timer", @"taskNow", @"Capture.Area" ]
      containsObject:u];
  if (!contrast) {
    b.layer.cornerRadius = 8;
    b.layer.cornerCurve = kCACornerCurveContinuous;
    b.layer.backgroundColor =
        [NSColor.blackColor blendedColorWithFraction:primary ? .24 : .095 ofColor:tone].CGColor;
  }
  b.contentTintColor = tone;
  if (!b.image && symbolForKey(u)) {
    NSImage *glyph = [NSImage imageWithSystemSymbolName:symbolForKey(u) accessibilityDescription:nil];
    if (glyph && [b.title sizeWithAttributes:@{NSFontAttributeName : b.font}].width + 33 < width) {
      b.image = [glyph imageWithSymbolConfiguration:[NSImageSymbolConfiguration
                                                        configurationWithPointSize:12
                                                                            weight:NSFontWeightMedium]];
      b.imagePosition = NSImageLeft;
      b.title = [@" " stringByAppendingString:b.title];
    }
  }
}
