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
    NSDictionary *previous =
        @{@"pages" : @{@"Home" : @[ @"m1" ]},
          @"actions" : @{},
          @"prefs" : @{@"silent" : @YES}};
    NSDictionary *merged = upgrade(config, previous);
    assert([merged[@"pages"][@"Home"] count] == 1 && merged[@"pages"][@"Devices"] &&
           merged[@"prefs"][@"fps"] && [merged[@"prefs"][@"silent"] boolValue]);
    Ribbon *r = [Ribbon new];
    r.cfg = config;
    r.row = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 994, 30)];
    r.row.wantsLayer = YES;
    r.fmt = [NSDateFormatter new];
    r.values = [NSMutableDictionary dictionary];
    r.runtime = [NSMutableDictionary dictionary];
    r.timers = [NSMutableArray array];
    r.intervals = [NSMutableArray array];
    r.scale = 25;
    r.mediaZoom = 1;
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
    r.cfg = config;
    [r go:@"Schedule"];
    [r scheduleActions:@"addClock"];
    assert(r.timers.count == 1);
    [r scheduleActions:@"queue0"];
    assert(!r.timers.count);
    [r scheduleActions:@"series"];
    assert(r.deadline > now() && r.intervals.count == 3);
    LevelSlider *bar = [[LevelSlider alloc] initWithFrame:NSMakeRect(0, 0, 100, 30)];
    bar.minValue = 0;
    bar.maxValue = 1;
    bar.doubleValue = .5;
    bar.prefs = @{@"cancel" : @YES, @"step" : @YES};
    [bar beginAt:NSMakePoint(90, 10)];
    [bar endAt:NSMakePoint(90, 10) cancel:NO];
    assert(fabs(bar.doubleValue - .51) < .001);
    [bar beginAt:NSMakePoint(30, 10)];
    [bar moveTo:NSMakePoint(80, 10)];
    [bar endAt:NSMakePoint(82, -12) cancel:NO];
    assert(fabs(bar.doubleValue - .51) < .001);
    NSLog(@"Page, design, timer queue, interval, migration and slider tests passed");
    for (int count = 3; count < 19; count++)
      for (int percent = 0; percent <= 100; percent += 5) {
        NSMutableArray *ids = [NSMutableArray arrayWithObjects:@"hub", @"volume", @"clock", nil];
        while (ids.count < count)
          [ids addObject:@"m1"];
        NSArray *frames = framesFor(ids, config[@"actions"], @[ @"volume", @"clock" ], 6, 80, percent, 6, NO);
        CGFloat cut = round(914 * percent / 100.);
        assert(frames.count == ids.count);
        for (NSValue *value in frames) {
          NSRect f = value.rectValue;
          assert(f.origin.x >= 0 && NSMaxX(f) <= 994 && f.size.width > 0);
          assert(NSMaxX(f) <= cut || f.origin.x >= cut + 80);
        }
      }
    assert([estimate(-1) isEqual:@"Estimating…"]);
    assert([zoneClock(@"UTC", 0) length] > 4);
    pid_t server, strip;
    barProcesses(&server, &strip);
    NSLog(@"Tests passed. Server running %d, Control Strip running %d", server > 0, strip > 0);
  }
  return 0;
}
