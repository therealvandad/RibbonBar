#define main ribbon_main
#import "main.m"
#undef main
int main(void) {
  @autoreleasepool {
    assert([convertText(31, @"aBC") isEqual:@"Abc"]);
    assert([convertText(35, @"one\ntwo") isEqual:@"- one\n- two"]);
    assert([convertText(39, @"  Quick brown Fox! ") isEqual:@"quick-brown-fox"]);
    assert([convertText(41, @"٠١٢") isEqual:@"۰۱۲"]);
    assert([convertText(47, @"123") isEqual:@"۱۲۳"]);
    assert([convertText(52, @"[ 1, 2 ]") isEqual:@"[1,2]"]);
    assert(!convertText(51, @"{bad"));
    assert([convertText(58, @"#0012ff") isEqual:@"rgb(0, 18, 255)"]);
    assert([duration(97) isEqual:@"01:37"]);
    [NSApplication sharedApplication];
    NSDictionary *config =
        [NSJSONSerialization JSONObjectWithData:[NSData dataWithContentsOfFile:@"default.json"]
                                        options:0
                                          error:nil];
    NSMutableDictionary *legacy = [config mutableCopy];
    legacy[@"prefs"] = @{@"dead" : @20};
    legacy[@"favorites"] = @[ @1 ];
    legacy[@"pages"] =
        @{@"Home" : @[ @"m1", @"seek" ],
          @"Playback" : @[ @"seek" ],
          @"Personal" : @[ @"clock" ]};
    legacy[@"actions"] = @{@"seek" : @{@"kind" : @"range"}};
    legacy[@"startup"] = @"Playback";
    NSDictionary *clean = coreSettings(config, legacy);
    assert(!clean[@"prefs"] && !clean[@"favorites"] && !clean[@"pages"][@"Playback"]);
    assert([clean[@"pages"][@"Home"] count] == 1 && clean[@"pages"][@"Personal"]);
    assert([clean[@"startup"] isEqual:@"Home"] && !clean[@"actions"][@"seek"]);
    Ribbon *r = [Ribbon new];
    r.cfg = config;
    r.row = [[RBCanvas alloc] initWithFrame:NSMakeRect(0, 0, 994, 30)];
    r.row.wantsLayer = YES;
    r.fmt = [NSDateFormatter new];
    r.values = [NSMutableDictionary dictionary];
    r.runtime = [NSMutableDictionary dictionary];
    r.cards = [@[ @[ @"A", @"B" ] ] mutableCopy];
    r.recents = [@[
      @"/Applications/Safari.app", @"/System/Applications/Calendar.app", @"/System/Applications/Music.app"
    ] mutableCopy];
    for (NSString *page in [config[@"pages"] allKeys]) {
      [r go:page];
      assert(r.row.subviews.count > 1);
      for (int offset = 7; offset < [config[@"pages"][page] count]; offset += 7) {
        r.offset = offset;
        [r render];
      }
    }
    for (int j = 0; j < [config[@"looks"] count]; j++) {
      NSMutableDictionary *theme = [config mutableCopy], *pages = [config[@"pages"] mutableCopy];
      pages[@"Home"] = config[@"looks"][j][@"keys"];
      theme[@"pages"] = pages;
      theme[@"look"] = @(j);
      r.cfg = theme;
      [r go:@"Home"];
      assert(r.tiles.count > 0);
    }
    NSMutableDictionary *oled = [config mutableCopy], *pages = [config[@"pages"] mutableCopy];
    pages[@"Home"] = @[ @"brightness", @"m1", @"volume", @"clock" ];
    oled[@"pages"] = pages;
    oled[@"floating"] = oled[@"contextKey"] = @YES;
    r.cfg = oled;
    r.front = @"com.apple.finder";
    [r go:@"Home"];
    RBCanvas *canvas = canvasOf(r.row);
    assert(canvas.active && [canvas.style[@"canvasAccent"] length] == 6);
    assert(r.tiles.count == 5 && [r.tiles[2].toolTip isEqual:@"Finder"]);
    [r hit:r.tiles[2]];
    assert([r.page isEqual:@"Finder"]);
    for (int i = 1; i <= 3; i += 2) {
      [r go:@"Home"];
      if (level(i == 1, NO, 0) < 0)
        continue;
      [r hit:r.tiles[i]];
      assert(r.tiles.count == 1 && [r.tiles.firstObject.uid isEqual:@"home"]);
      BOOL wide = NO;
      for (NSView *v in r.row.subviews)
        if ([v isKindOfClass:NSSlider.class] && v.frame.size.width > 840)
          wide = YES;
      assert(wide);
      [[canvas snapshot].TIFFRepresentation writeToFile:@"build/canvas-rail.tiff" atomically:YES];

      [r hit:r.tiles.firstObject];
      assert(r.tiles.count == 5 && !r.runtime[@"expanded"]);
      NSLog(@"Expanded slider %d and returned home", i);
    }
    oled[@"contextKey"] = @NO;
    [r go:@"Home"];
    assert(!r.tiles[2].toolTip);
    [r hit:r.tiles.firstObject];
    assert([r.page isEqual:@"hub"] && r.tiles.count == 6);
    [r hit:r.tiles.lastObject];
    assert(r.tiles.count > 6 && r.runtime[@"allPages"]);
    [r go:@"Home"];
    assert(!r.runtime[@"allPages"]);
    NSLog(@"Core pages, design, migration and slider tests passed");
    [r openPalette];
    assert(r.row.subviews.count > 4);
    [r baseStrip];
    [r alphabet];
    RBPad *index = r.row.subviews.lastObject;
    [index point:NSMakePoint(500, 15) phase:0];
    [index point:NSMakePoint(500, 15) phase:2];
    assert([r.page isEqual:@"hub"] && r.offset > 0);
    NSInteger position = r.offset;
    for (Tile *b in r.tiles)
      if ([config[@"actions"][b.uid][@"kind"] isEqual:@"page"]) {
        [r hit:b];
        break;
      }
    [r hit:r.tiles.firstObject];
    assert([r.page isEqual:@"hub"] && r.offset == position);
    [r clean];
    [r go:@"Write"];
    assert(r.lockUntil > now() && [r.page isEqual:@"hub"]);
    [r unlock];
    [r go:@"Write"];
    assert([r.page isEqual:@"Write"]);
    assert([keyHint(@"cs4") isEqual:@"⇧⌘4"]);
    assert(rbIndex(1, 7) == 6);
    NSLog(@"Smart navigation, return position, command labels and lock passed");
    NSDictionary *opts = config[@"smart"];
    NSArray *select = rbCandidates(@"test.any.app", @"selection", YES, NO, opts);
    assert([select[0] isEqual:@"Copy"] && [select[1] isEqual:@"Find"]);
    assert(![rbCandidates(@"test.any.app", @"secure", YES, YES, opts) count]);
    assert(![rbCandidates(@"test.any.app", @"typing", NO, NO, opts) containsObject:@"Words"]);
    assert(!rbPair(@"1 1", select) && !rbPair(@"0 99", select) && !rbPair(@"run code", select));
    assert([rbPair(@"1 0", select).firstObject isEqual:@"Find"]);
    [r go:@"Home"];
    r.livePID = NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier;
    [r applyPair:@[ @"Focus", @"Timer" ] model:YES];
    assert(r.tiles.count == 7);
    Tile *adaptive = nil;
    for (Tile *b in r.tiles)
      if ([b.recommendation isEqual:@"Focus"])
        adaptive = b;
    assert(adaptive);
    [r applyPair:@[ @"Timer", @"Focus" ] model:YES];
    assert([r.livePair.firstObject isEqual:@"Focus"] && [r.tiles containsObject:adaptive]);
    NSImage *homeShot = [canvas snapshot];
    assert(homeShot.size.width == 994 && homeShot.size.height == 30);
    [homeShot.TIFFRepresentation writeToFile:@"build/canvas-home.tiff" atomically:YES];
    [canvas touchAt:120];
    if (!canvas.reduced)
      assert(canvas.downX == 120 && canvas.frames.valid);
    r.usedControls = [NSMutableDictionary dictionary];
    adaptive.appPID = -1;
    [r hit:adaptive];
    assert([r.page isEqual:@"Home"]);
    adaptive.appPID = r.livePID;
    [r hit:adaptive];
    assert([r.page isEqual:@"Focus"]);
    NSArray *pool = @[ @"Focus", @"Timer", @"Clock" ];
    assert([[r availableControls:pool pid:r.livePID] isEqual:@[ @"Timer" ]]);
    assert([[r availableControls:pool pid:-2] containsObject:@"Focus"]);
    r.usedControls[[NSString stringWithFormat:@"%d/Focus", r.livePID]] = @(now() - 125);
    assert([[r availableControls:pool pid:r.livePID] containsObject:@"Focus"]);
    if (!canvas.reduced && ![config[@"motion"] isEqual:@"None"]) {
      assert(canvas.outgoing);
      canvas.changed = now() - .095;
      assert([canvas frameWithMotion:YES].size.width == 994);
    }
    NSLog(@"Adaptive control routing, private input suppression and model validation passed");
    [[canvas snapshot].TIFFRepresentation writeToFile:@"build/canvas-page.tiff" atomically:YES];
    [r strip:@"Test"
          items:@[ @"Options",
                   @{@"t" : @"Gain",
                     @"x" : @.3},
                   @"Done" ]
        handler:^(NSInteger i, double v, NSInteger phase){
        }];
    assert([canvas.sceneName isEqual:@"tool.Test"]);
    [[canvas snapshot].TIFFRepresentation writeToFile:@"build/canvas-tool.tiff" atomically:YES];
    [canvas prepare:config name:@"quiet" reduced:YES];
    assert(!canvas.outgoing && !canvas.frames);
    NSMutableDictionary *off = [config mutableCopy], *prefs = [config[@"smart"] mutableCopy];
    prefs[@"canvas"] = @NO;
    off[@"smart"] = prefs;
    [canvas prepare:off name:@"classic" reduced:NO];
    assert(!canvas.active);
    pid_t server, strip;
    barProcesses(&server, &strip);
    NSLog(@"Tests passed. Server running %d, Control Strip running %d", server > 0, strip > 0);
  }
  return 0;
}
