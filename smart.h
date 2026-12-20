#define R self.runtime
#define OPTIONS self.cfg[@"smart"]
#define ON(x) [OPTIONS[@x] boolValue]
#define RBWeak __weak Ribbon *owner = self
#define RBStrong                                                                                             \
  Ribbon *s = owner;                                                                                         \
  if (!s)                                                                                                    \
  return
- (void)baseStrip {
  [R removeObjectForKey:@"workActive"];
  [self endTransient];
  [self render];
}
- (void)endTransient {
  if (self.onExit) {
    void (^done)(void) = self.onExit;
    self.onExit = nil;
    done();
  }
  [R removeObjectsForKeys:@[ @"surface", @"pendingSurface", @"activeTouch", @"frozen", @"confirm" ]];
}
- (void)strip:(NSString *)name
        items:(NSArray *)items
      handler:(void (^)(NSInteger, double, NSInteger))handler {
  if (R[@"privateMode"] && ![name isEqual:@"Private"] && ![name isEqual:@"Private slides"] &&
      ![name isEqual:@"Clean"])
    return;
  if (self.lockUntil > now() && ![name isEqual:@"Clean"])
    return;
  if (R[@"activeTouch"] && ON("freeze")) {
    __weak Ribbon *owner = self;
    R[@"pendingSurface"] = [^{
      [owner strip:name items:items handler:handler];
    } copy];
    return;
  }
  if (![R[@"surface"] isEqual:name])
    [self endTransient];
  if (![@[
        @"Private", @"Private slides", @"Scrub", @"Sound", @"Mic permission", @"Browse", @"Reading", @"Index",
        @"Tools", @"Finder", @"Windows", @"Capture"
      ] containsObject:name] &&
      ![name isEqual:@"Clean"] && ![name isEqual:@"Confirm"] && ![name isEqual:@"Notice"]) {
    NSMutableArray *shown = [NSMutableArray array], *indices = [NSMutableArray array],
                   *controls = [NSMutableArray array];
    for (NSInteger j = 0; j < items.count; j++) {
      id item = items[j];
      NSMutableDictionary *entry =
          [item isKindOfClass:NSDictionary.class] ? [item mutableCopy] : [@{@"t" : item} mutableCopy];
      NSString *slot = [NSString stringWithFormat:@"%@.%lu.%ld", name, items.count, (long)j];
      NSDictionary *pref = OPTIONS[@"overrides"][slot];
      [controls
          addObject:@{@"id" : slot, @"label" : [NSString stringWithFormat:@"Position %ld", (long)j + 1]}];
      if ([pref[@"hide"] boolValue])
        continue;
      if ([pref[@"color"] length])
        entry[@"color"] = pref[@"color"];
      if (pref[@"scale"])
        entry[@"w"] = @(([entry[@"w"] doubleValue] ?: 1) * [pref[@"scale"] doubleValue]);
      [shown addObject:entry];
      [indices addObject:@(j)];
    }
    R[@"controlList"] = controls;
    R[@"controlName"] = name;
    if (shown.count) {
      void (^original)(NSInteger, double, NSInteger) = [handler copy];
      handler = ^(NSInteger idx, double value, NSInteger phase) {
        original([indices[idx] integerValue], value, phase);
      };
      items = shown;
    }
  }
  if ([R[@"surface"] isEqual:@"Video"] && !self.reduced &&
      [items.firstObject isKindOfClass:NSDictionary.class] && self.row.subviews.count > 1) {
    RBPad *old = self.row.subviews[1];
    NSString *next = items.firstObject[@"t"];
    if ([old isKindOfClass:RBPad.class] && ![old.caption isEqual:next] && [next containsString:@"Pause"]) {
      CATransition *transition = [CATransition animation];
      transition.duration = .17;
      transition.type = kCATransitionFade;
      [self.row.layer addAnimation:transition forKey:@"playing"];
    }
  }
  R[@"surface"] = name;
  NSArray *all = [@[ @{@"t" : @"‹", @"w" : @.44} ] arrayByAddingObjectsFromArray:items];
  double total = 0;
  for (id item in all)
    total += [item isKindOfClass:NSDictionary.class] ? [item[@"w"] doubleValue] ?: 1 : 1;
  double left = 0;
  NSMutableArray *views = [NSMutableArray array];
  RBWeak;
  for (NSInteger j = 0; j < all.count; j++) {
    id item = all[j];
    NSDictionary *d = [item isKindOfClass:NSDictionary.class] ? item : @{@"t" : item};
    double width = 994 * ([d[@"w"] doubleValue] ?: 1) / total;
    RBPad *pad =
        [[RBPad alloc] initWithFrame:NSMakeRect(round(left), 0, round(left + width) - round(left), 30)];
    left += width;
    NSString *t = d[@"t"] ?: @"";
    pad.caption = shortLabel(t, MAX(2, (NSInteger)(width / 7) - 1));
    pad.tapAction = ![d[@"drag"] boolValue];
    if (pad.tapAction) {
      pad.accessibilityElement = YES;
      pad.accessibilityRole = NSAccessibilityButtonRole;
    }
    pad.accessibilityLabel = j ? (d[@"alt"] ?: t) : @"Return to Touch Bar";
    pad.picture = [d[@"image"] isKindOfClass:NSImage.class] ? d[@"image"] : inlineImage(d[@"image"]);
    if (d[@"x"])
      pad.marker = [d[@"x"] doubleValue];
    pad.color = d[@"color"] ? rgb(d[@"color"]) : j ? pageTone(name) : rgb(@"E0E7F5");
    __weak RBPad *weakPad = pad;
    pad.move = ^(double x, NSInteger phase) {
      RBStrong;
      if (s.lockUntil > now() || s.resting || weakPad.superview != s.row || weakPad.hidden ||
          ![s.runtime[@"surface"] isEqual:name])
        return;
      if (s.runtime[@"activeTouch"] && [s.runtime[@"activeTouch"] integerValue] != j)
        return;
      if (phase != 0 && !s.runtime[@"activeTouch"])
        return;
      s.runtime[@"lastContact"] = @(now());
      if (phase == 0)
        s.runtime[@"activeTouch"] = @(j);
      if (phase >= 2)
        [s.runtime removeObjectForKey:@"activeTouch"];
      if (d[@"drag"]) {
        weakPad.marker = x;
      }
      void (^pending)(void) = s.runtime[@"pendingSurface"];
      if (phase >= 2)
        [s.runtime removeObjectForKey:@"pendingSurface"];
      if (!j) {
        if (phase == 2)
          [s baseStrip];
        return;
      }
      if (phase == 2 || d[@"drag"])
        handler(j - 1, x, phase);
      if (phase >= 2 && pending && weakPad.superview)
        pending();
    };
    [views addObject:pad];
  }
  [canvasOf(self.row) prepare:C name:[@"tool." stringByAppendingString:name] reduced:self.reduced];
  self.row.subviews = views;
  self.row.needsDisplay = YES;
}
- (void)message:(NSString *)msg {
  [self strip:@"Notice"
        items:@[ msg ]
      handler:^(NSInteger i, double x, NSInteger phase){
      }];
}
- (NSString *)suggestion {
  NSString *bid = self.front ?: @"";
  NSString *assigned = OPTIONS[@"assignments"][bid];
  if (assigned.length)
    return assigned;
  if ([bid isEqual:@"com.apple.finder"])
    return @"Files";
  if ([bid isEqual:@"com.apple.Music"] || [bid isEqual:@"com.spotify.client"])
    return @"Mix";
  if ([bid isEqual:@"us.zoom.xos"])
    return @"Talk";
  if ([bid isEqual:@"com.apple.TextEdit"] || [bid isEqual:@"com.apple.iWork.Pages"])
    return @"Words";
  if ([bid isEqual:@"com.apple.Preview"])
    return @"Capture";
  if ([bid containsString:@"Powerpoint"] || [bid containsString:@"Keynote"])
    return @"Windows";
  return @"";
}
- (void)chooseTool:(NSString *)tool {
  [R removeObjectForKey:@"workActive"];
  if (self.onExit)
    [self endTransient];
  if ([tool isEqual:@"Clean"]) {
    [self clean];
    return;
  }
  if ([tool isEqual:@"Windows"]) {
    [self windowsPanel];
    return;
  }
  if ([tool isEqual:@"Files"]) {
    [self filesPanel];
    return;
  }
  if ([tool isEqual:@"Mix"]) {
    [self mixPanel];
    return;
  }
  if ([tool isEqual:@"Capture"]) {
    [self capturePanel];
    return;
  }
  if ([tool isEqual:@"Talk"]) {
    [self talkPanel];
    return;
  }
  if ([tool isEqual:@"Mic"]) {
    [self micPanel];
    return;
  }
  if ([tool isEqual:@"Browse"]) {
    [self browse];
    return;
  }
  if ([tool isEqual:@"Words"]) {
    [self words];
    return;
  }
  if ([tool isEqual:@"Index"]) {
    [self alphabet];
    return;
  }
  [self work:tool];
}
- (void)palette {
  NSArray *order = OPTIONS[@"tools"];
  NSMutableArray *names = [order mutableCopy];
  NSString *first = [self suggestion];
  if (ON("suggest") && [names containsObject:first]) {
    [names removeObject:first];
    [names insertObject:first atIndex:0];
  }
  if (!names.count) {
    [self studioOpen];
    return;
  }
  NSUInteger start = [R[@"paletteOffset"] unsignedIntegerValue];
  if (start >= names.count)
    start = 0;
  NSMutableArray *visible =
      [[names subarrayWithRange:NSMakeRange(start, MIN(5, names.count - start))] mutableCopy];
  if (names.count > 5)
    [visible addObject:@"More ›"];
  RBWeak;
  [self strip:@"Tools"
        items:visible
      handler:^(NSInteger i, double x, NSInteger phase) {
        RBStrong;
        if ([visible[i] isEqual:@"More ›"]) {
          s.runtime[@"paletteOffset"] = @(start + 5);
          [s palette];
        } else
          [s chooseTool:visible[i]];
      }];
}
- (void)openPalette {
  R[@"paletteOffset"] = @0;
  [self palette];
}
- (void)clean {
  int secs = MAX(3, MIN(120, [OPTIONS[@"lock"] intValue]));
  [self resetClipboardSignal];
  self.lockUntil = now() + secs;
  [self strip:@"Clean"
        items:@[ [NSString stringWithFormat:@"Cleaning  ·  %d s     Use the RibbonBar menu to unlock", secs] ]
      handler:^(NSInteger i, double x, NSInteger p){
      }];
}
- (void)unlock {
  if (self.lockUntil) {
    [self resetClipboardSignal];
    self.lockUntil = 0;
    [self baseStrip];
  }
}
- (void)alphabet {
  NSArray *sorted = [[PAGES allKeys] sortedArrayUsingSelector:@selector(localizedStandardCompare:)];
  RBWeak;
  [self strip:@"Index"
        items:@[
          @{@"t" : [letters() componentsJoinedByString:@"     "],
            @"drag" : @YES}
        ]
      handler:^(NSInteger i, double x, NSInteger phase) {
        RBStrong;
        NSString *letter = letters()[rbIndex(x, 26)];
        NSInteger pos = 0;
        for (NSString *p in sorted) {
          if ([p localizedCaseInsensitiveCompare:letter] != NSOrderedAscending)
            break;
          pos++;
        }
        if (phase == 2) {
          [s endTransient];
          s.page = @"hub";
          s.runtime[@"allPages"] = @YES;
          NSInteger m = [s pageSize];
          s.offset = MIN(pos, sorted.count - 1) / m * m;
          [s render];
        }
      }];
}
- (void)words {
  RBWeak;
  __block int old = 0;
  [self strip:@"Write"
        items:@[
          @{@"t" : @"‹    Slide by word    ·    Hold Shift to select    ›",
            @"drag" : @YES,
            @"w" : @4},
          @"Editor"
        ]
      handler:^(NSInteger i, double x, NSInteger phase) {
        RBStrong;
        if (i) {
          [s work:@"Editor"];
          return;
        }
        int tick = floor(x * [s.cfg[@"smart"][@"ticks"] intValue]);
        if (!phase) {
          old = tick;
          return;
        }
        if (phase == 3)
          return;
        while (tick != old) {
          BOOL right = tick > old;
          old += right ? 1 : -1;
          [s shortcut:[(NSEvent.modifierFlags & NSEventModifierFlagShift ? @"os" : @"o")
                          stringByAppendingString:right ? @"right" : @"left"]];
        }
      }];
}
- (void)rememberAdjustment:(NSSlider *)slider {
  if (!ON("undo") || self.row.subviews.count == 0)
    return;
  NSString *uid = slider.tag == 101 ? @"light" : @"volume";
  if (![R[@"undoKey"] isEqual:uid] ||
      now() - [R[@"undoTime"] doubleValue] > [OPTIONS[@"undoSeconds"] doubleValue]) {
    float z = level(slider.tag == 101, NO, 0);
    if (z < 0)
      return;
    R[@"undoValue"] = @(z);
    R[@"undoKey"] = uid;
  }
  R[@"undoTime"] = @(now());
  for (Tile *b in self.tiles)
    if ([b.uid isEqual:@"home"] || [b.uid isEqual:@"edit"]) {
      if (!R[@"undoTile"]) {
        R[@"undoTile"] = b;
        R[@"undoIcon"] = b.image ?: NSNull.null;
        R[@"undoPosition"] = @(b.imagePosition);
        R[@"undoLabel"] = b.accessibilityLabel ?: @"";
      }
      b.accessibilityLabel = @"Undo adjustment";
      b.image = [NSImage imageWithSystemSymbolName:@"arrow.uturn.backward.circle.fill"
                          accessibilityDescription:@"Undo adjustment"];
      b.imagePosition = NSImageOnly;
      break;
    }
}
- (void)forgetAdjustment {
  Tile *b = R[@"undoTile"];
  if (b) {
    b.image = R[@"undoIcon"] == NSNull.null ? nil : R[@"undoIcon"];
    b.imagePosition = [R[@"undoPosition"] intValue];
    b.accessibilityLabel = R[@"undoLabel"];
  }
  [R removeObjectsForKeys:@[
    @"undoTile", @"undoKey", @"undoIcon", @"undoValue", @"undoTime", @"undoPosition", @"undoLabel"
  ]];
}
- (void)smartTick {
  if (self.lockUntil && now() >= self.lockUntil)
    [self unlock];
  if (self.lockUntil) {
    RBPad *p = self.row.subviews.lastObject;
    if ([p isKindOfClass:RBPad.class]) {
      p.caption = [NSString stringWithFormat:@"Cleaning  ·  %.0f s     Use the RibbonBar menu to unlock",
                                             ceil(self.lockUntil - now())];
      p.needsDisplay = YES;
    }
    return;
  }
  if (R[@"undoTime"] && now() - [R[@"undoTime"] doubleValue] > [OPTIONS[@"undoSeconds"] doubleValue])
    [self forgetAdjustment];
  if (R[@"surface"])
    return;
  BOOL hints = ON("command") && (NSEvent.modifierFlags & NSEventModifierFlagCommand);
  for (Tile *b in self.tiles) {
    NSDictionary *a = A[b.uid];
    if (![a[@"kind"] isEqual:@"key"] || ![a[@"value"] length])
      continue;
    if (hints && !b.original) {
      b.original = b.title;
      b.priorPosition = b.imagePosition;
      b.imagePosition = NSNoImage;
      b.title = keyHint(a[@"value"]);
    } else if (!hints && b.original) {
      b.title = b.original;
      b.imagePosition = b.priorPosition;
      b.original = nil;
    }
  }
}
- (void)stageTouch:(NSDictionary *)model {
  NSArray *row = model[@"row"];
  if (!row.count || row.count > 18)
    return;
  RBWeak;
  [self strip:model[@"name"] ?: @"Work"
        items:row
      handler:^(NSInteger i, double x, NSInteger phase) {
        RBStrong;
        [s sendWork:@"touch(key,x,phase)" data:@{@"key" : row[i][@"key"], @"x" : @(x), @"phase" : @(phase)}];
      }];
}
