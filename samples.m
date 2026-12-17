// Offline sample renderer. Only the shipped defaults are read.
#define main ribbon_main
#import "main.m"
#undef main
int main(void) {
  @autoreleasepool {
    [NSApplication sharedApplication];
    NSDictionary *settings =
        [NSJSONSerialization JSONObjectWithData:[NSData dataWithContentsOfFile:@"default.json"]
                                        options:0
                                          error:nil];
    int index = 0;
    for (NSDictionary *l in settings[@"looks"])
      @autoreleasepool {
        index++;
        NSImage *img = [[NSImage alloc] initWithSize:NSMakeSize(1000, 30)];
        [img lockFocusFlipped:YES];
        box(0, 0, 1000, 30, NSColor.blackColor);
        NSColor *ink = rgb(l[@"accent"]);
        NSArray *keys = l[@"keys"];
        double total = 0;
        for (NSString *k in keys)
          total += [settings[@"actions"][k][@"w"] doubleValue];
        double x = 12;
        for (NSString *k in keys) {
          NSDictionary *a = settings[@"actions"][k];
          NSString *kind = a[@"kind"];
          double w = (976 - 8 * (keys.count - 1)) * [a[@"w"] doubleValue] / total;
          [NSGraphicsContext saveGraphicsState];
          NSAffineTransform *tr = [NSAffineTransform transform];
          [tr translateXBy:x yBy:0];
          [tr concat];
          NSRectClip(NSMakeRect(0, 0, w, 30));
          if ([kind isEqual:@"art"])
            [[NSColor blackColor] setFill];
          if ([kind isEqual:@"art"])
            art(k, 2.4, w, ink);
          else if ([kind isEqual:@"level"]) {
            if (!scene(k, 2.4, w, 30, .6, ink))
              collectionSlider(k, 2.4, w, 30, .6, ink);
          } else {
            [rgb(l[@"bg"]) setFill];
            [pill(0, 1, w, 28) fill];
            NSString *str = @{
              @"clock" : @"10:10",
              @"timer" : @"25:00",
              @"battery" : @"80%",
              @"cpu" : @"CPU 20%",
              @"m0" : @"◀◀",
              @"m1" : @"▶ Ⅱ",
              @"m2" : @"▶▶",
              @"volume" : @"Volume ━━━●──",
              @"brightness" : @"Light ━●───"
            }[k]
                                ?: a[@"label"];
            NSDictionary *attrs = @{
              NSForegroundColorAttributeName : ink,
              NSFontAttributeName : [NSFont systemFontOfSize:12 weight:NSFontWeightMedium]
            };
            [str drawAtPoint:NSMakePoint((w - [str sizeWithAttributes:attrs].width) / 2, 7)
                withAttributes:attrs];
          }
          [NSGraphicsContext restoreGraphicsState];
          x += w + 8;
        }
        [img unlockFocus];
        NSBitmapImageRep *r = [NSBitmapImageRep imageRepWithData:img.TIFFRepresentation];
        NSData *png = [r representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
        if (![png writeToFile:[NSString stringWithFormat:@"gallery/%02d.png", index] atomically:YES])
          return 1;
      }
    NSLog(@"Generated %d sample strips", index);
  }
  return 0;
}
