- (void)contextualIcon:(Tile *)b {
  if (!ON("autoContext") || !ON("suggest"))
    return;
  NSString *tool = self.suggestion;
  NSDictionary *glyphs = @{
    @"Files" : @"folder",
    @"Windows" : @"macwindow",
    @"Words" : @"text.cursor",
    @"Mix" : @"waveform",
    @"Talk" : @"mic",
    @"Capture" : @"viewfinder",
    @"AI" : @"sparkles",
    @"Editor" : @"pencil",
    @"Canvas" : @"paintbrush",
    @"Slides" : @"play.rectangle",
    @"Video" : @"film",
    @"Browse" : @"globe",
    @"Mic" : @"mic.circle",
    @"Index" : @"textformat",
    @"Clean" : @"drop"
  };
  NSString *symbol = [OPTIONS[@"tools"] containsObject:tool] ? glyphs[tool] : nil;
  b.image = [NSImage imageWithSystemSymbolName:symbol ?: @"square.grid.2x2.fill"
                      accessibilityDescription:@"Tap for pages, hold for tools"];
}
// The original tracking view remains attached until touch-up.
- (void)prepareTile:(Tile *)b {
  NSString *u = b.uid;
  NSDictionary *a = A[u];
  BOOL grid = [u isEqual:@"hub"], title = [u isEqual:@"home"],
       step = [@[ @"next", @"back" ] containsObject:u];
  BOOL meter = b.meter > 0;
  if (ON("tokens")) {
    NSString *role =
        grid || title || step || [u isEqual:@"edit"] ? @"nav"
        : ([@[ @"clock", @"cpu", @"disk", @"ram", @"battery", @"timer", @"date", @"elapsed", @"count" ]
               containsObject:u] ||
           [u hasPrefix:@"live"])
            ? @"read"
            : @"act";
    NSDictionary *style = OPTIONS[role];
    b.contentTintColor = rgb(style[@"color"]);
    b.font =
        [NSFont systemFontOfSize:[style[@"size"] doubleValue]
                          weight:[style[@"bold"] boolValue] ? NSFontWeightSemibold : NSFontWeightRegular];
  }
  b.roll = ON("roll") && !self.reduced;
  if (grid && [self.page isEqual:@"Home"])
    [self contextualIcon:b];
  if (grid && ON("suggest") && [self.page isEqual:@"Home"] &&
      [OPTIONS[@"tools"] containsObject:self.suggestion]) {
    b.contentTintColor = rgb(@"88ECC5");
    b.halo = b.contentTintColor;
    b.accessibilityLabel = [@"Pages, hold for " stringByAppendingString:self.suggestion];
  }
  if (!b.enabled) {
    b.enabled = YES;
    b.reason = @"The selected app or folder is missing. Change it in Studio.";
    b.alphaValue = .38;
  }
  if (!self.floating || !(grid || title || step || meter))
    return;
  b.allowedTouchTypes = NSTouchTypeMaskDirect;
  RBWeak;
  __weak Tile *target = b;
  b.track = ^(double x, NSInteger phase) {
    RBStrong;
    [s track:target at:x phase:phase];
  };
}
- (void)doubleTitle:(Tile *)b {
  if (!ON("doubleTitle") || R[@"expanded"]) {
    [self hit:b];
    return;
  }
  if (R[@"titleTap"]) {
    [R removeObjectForKey:@"titleTap"];
    NSString *p = R[@"previousTool"] ?: self.lastPage;
    if (p && PAGES[p])
      [self go:p];
    else
      [self hit:b];
    return;
  }
  id token = [NSObject new];
  R[@"titleTap"] = token;
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW, [OPTIONS[@"doubleTime"] doubleValue] * NSEC_PER_SEC),
                 dispatch_get_main_queue(), ^{
                   if (R[@"titleTap"] == token) {
                     [R removeObjectForKey:@"titleTap"];
                     if (b.superview)
                       [self hit:b];
                   }
                 });
}
- (void)track:(Tile *)b at:(double)x phase:(NSInteger)phase {
  if (!b || self.lockUntil || self.resting || b.superview != self.row)
    return;
  if (R[@"frozen"] && R[@"frozen"] != b)
    return;
  R[@"lastContact"] = @(now());
  NSString *u = b.uid;
  BOOL grid = [u isEqual:@"hub"], title = [u isEqual:@"home"], meter = b.meter > 0;
  if (phase == 0) {
    R[@"frozen"] = b;
    R[@"startX"] = @(x);
    [b highlight:YES];
    if (grid) {
      dispatch_after(dispatch_time(DISPATCH_TIME_NOW, [OPTIONS[@"hold"] doubleValue] * NSEC_PER_SEC),
                     dispatch_get_main_queue(), ^{
                       if (R[@"frozen"] != b || !b.superview)
                         return;
                       NSArray *list = OPTIONS[@"tools"];
                       if (!list.count)
                         return;
                       NSMutableArray *names = [list mutableCopy];
                       NSString *first = self.suggestion;
                       if (ON("suggest") && [names containsObject:first]) {
                         [names removeObject:first];
                         [names insertObject:first atIndex:0];
                       }
                       for (NSString *uid in OPTIONS[@"oneShot"])
                         if (A[uid])
                           [names addObject:[@"!" stringByAppendingString:uid]];
                       R[@"detour"] = names;
                       [self overlay:[NSString stringWithFormat:@"Release for %@    ·    slide for more",
                                                                names.firstObject]
                              anchor:.5];
                     });
    }
    return;
  }
  if (R[@"frozen"] != b)
    return;
  double delta = x - [R[@"startX"] doubleValue];
  if (phase == 1) {
    if (grid && R[@"detour"] && fabs(delta) > .028) {
      NSArray *list = R[@"detour"];
      NSUInteger i = rbIndex(x, list.count);
      R[@"picked"] = @(i);
      [self overlay:[NSString stringWithFormat:@"‹    %@    ·    %lu / %lu    ›",
                                               [list[i] hasPrefix:@"!"]
                                                   ? A[[list[i] substringFromIndex:1]][@"label"]
                                                   : list[i],
                                               i + 1, list.count]
             anchor:x];
    } else if (meter && ON("continuous") && (fabs(delta) > .012 || R[@"sliding"])) {
      BOOL light = b.meter == 1;
      if (!R[@"sliding"]) {
        float start = level(light, NO, 0);
        if (start < 0)
          return;
        R[@"sliding"] = @(start);
      }
      double start = [R[@"sliding"] doubleValue], a = [R[@"startX"] doubleValue];
      double v =
          MAX(light ? .04 : 0,
              MIN(1, start + delta * (delta < 0 ? start / MAX(.001, a) : (1 - start) / MAX(.001, 1 - a))));
      level(light, YES, v);
      [self overlay:[NSString stringWithFormat:@"%@     %.0f%%", light ? @"Brightness" : @"Volume", 100 * v]
             anchor:x];
    } else if (!grid && !meter && !title && ON("swipe") && fabs(delta) > .01) {
      NSInteger m = [self pageSize];
      NSArray *list = [self.page isEqual:@"hub"]
                          ? [[PAGES allKeys] sortedArrayUsingSelector:@selector(localizedStandardCompare:)]
                          : PAGES[self.page];
      if (list.count > m) {
        NSInteger off = [u isEqual:@"next"] ? self.offset + m : self.offset - m;
        if (off < 0)
          off = (list.count - 1) / m * m;
        if (off >= list.count)
          off = 0;
        NSMutableArray *names = [NSMutableArray array];
        for (NSInteger j = off; j < MIN(off + m, list.count); j++)
          [names addObject:[self.page isEqual:@"hub"] ? list[j] : A[list[j]][@"label"] ?: @""];
        [self overlay:[names componentsJoinedByString:@"     "] anchor:x];
        NSTextField *f = R[@"overlay"];
        CGFloat peek = MIN(1, fabs(delta) * 5);
        f.frame = NSMakeRect(([u isEqual:@"next"] ? -1 : 1) * 994 * (1 - peek), 0, 994, 30);
      }
    }
    return;
  }
  [b highlight:NO];
  BOOL preview = R[@"overlay"] != nil;
  [R[@"overlay"] removeFromSuperview];
  NSArray *list = R[@"detour"];
  NSUInteger idx = [R[@"picked"] unsignedIntegerValue];
  NSNumber *original = R[@"sliding"];
  [R removeObjectsForKeys:@[ @"frozen", @"detour", @"picked", @"startX", @"overlay", @"sliding" ]];
  if (original) {
    BOOL light = b.meter == 1;
    if (phase == 3)
      level(light, YES, original.floatValue);
    else if (ON("undo")) {
      [self hit:b];
      R[@"undoTime"] = @(now());
      R[@"undoValue"] = original;
      R[@"undoKey"] = light ? @"light" : @"volume";
      for (NSView *v in self.row.subviews)
        if ([v isKindOfClass:NSSlider.class])
          [self rememberAdjustment:(NSSlider *)v];
    }
    return;
  }
  if (phase == 3)
    return;
  if (list) {
    NSString *item = list[idx];
    if ([item hasPrefix:@"!"]) {
      Tile *temp = [Tile new];
      temp.uid = [item substringFromIndex:1];
      [self hit:temp];
    } else
      [self chooseTool:item];
    return;
  }
  if (preview && fabs(delta) < .08)
    return;
  if (title)
    [self doubleTitle:b];
  else
    [self hit:b];
}
- (void)overlay:(NSString *)msg anchor:(double)x {
  NSTextField *field = R[@"overlay"];
  if (!field) {
    field = [NSTextField labelWithString:@""];
    field.alignment = NSTextAlignmentCenter;
    field.font = [NSFont systemFontOfSize:15 weight:NSFontWeightMedium];
    field.backgroundColor = NSColor.blackColor;
    field.drawsBackground = YES;
    field.textColor = rgb(@"94E2CD");
    field.frame = NSMakeRect(0, 0, 994, 30);
    [self.row addSubview:field];
    R[@"overlay"] = field;
  }
  field.stringValue = msg;
  if (R[@"sliding"]) {
    field.wantsLayer = YES;
    CAGradientLayer *track = (id)field.layer.sublayers.lastObject;
    if (![track isKindOfClass:CAGradientLayer.class]) {
      track = [CAGradientLayer layer];
      track.colors = @[ (id)rgb(@"499ABE").CGColor, (id)rgb(@"91F4CC").CGColor ];
      track.startPoint = CGPointMake(0, .5);
      track.endPoint = CGPointMake(1, .5);
      [field.layer addSublayer:track];
    }
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    track.frame = CGRectMake(0, 26, 994 * x, 3);
    [CATransaction commit];
  }
}
