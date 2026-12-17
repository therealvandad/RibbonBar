#import <Cocoa/Cocoa.h>
int main(int argc, char **argv) {
  @autoreleasepool {
    [NSApplication sharedApplication];
    NSString *dir = @(argv[1]);
    for (int n = 16; n <= 512; n *= 2)
      for (int scale = 1; scale <= 2; scale++) {
        int px = n * scale;
        NSBitmapImageRep *bitmap = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL
                                                                           pixelsWide:px
                                                                           pixelsHigh:px
                                                                        bitsPerSample:8
                                                                      samplesPerPixel:4
                                                                             hasAlpha:YES
                                                                             isPlanar:NO
                                                                       colorSpaceName:NSDeviceRGBColorSpace
                                                                          bytesPerRow:0
                                                                         bitsPerPixel:0];
        [NSGraphicsContext saveGraphicsState];
        NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithBitmapImageRep:bitmap];
        NSAffineTransform *t = NSAffineTransform.transform;
        [t scaleBy:px / 1024.];
        [t concat];
        NSBezierPath *bg = [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(80, 80, 864, 864)
                                                           xRadius:203
                                                           yRadius:203];
        [[[NSGradient alloc] initWithStartingColor:[NSColor colorWithRed:.03 green:.04 blue:.10 alpha:1]
                                       endingColor:[NSColor colorWithRed:.16 green:.17 blue:.3
                                                                   alpha:1]] drawInBezierPath:bg angle:90];
        for (int j = 0; j < 3; j++) {
          NSBezierPath *p = [NSBezierPath bezierPath];
          for (int i = 0; i <= 640; i++) {
            double u = i / 640., y = 512 + (1 - j) * 136 + sin(u * M_PI * 2 + j * .64) * 84;
            if (i == 0)
              [p moveToPoint:NSMakePoint(192, y)];
            else
              [p lineToPoint:NSMakePoint(192 + i, y)];
          }
          p.lineWidth = 76;
          p.lineCapStyle = NSLineCapStyleRound;
          [@[
            [NSColor colorWithRed:.57 green:.43 blue:1 alpha:1],
            [NSColor colorWithRed:.28 green:.7 blue:1 alpha:1],
            [NSColor colorWithRed:.28 green:1 blue:.8 alpha:1]
          ][j] setStroke];
          [p stroke];
        }
        [NSGraphicsContext restoreGraphicsState];
        NSString *name = [NSString stringWithFormat:@"icon_%dx%d%@.png", n, n, scale == 2 ? @"@2x" : @""];
        [[bitmap representationUsingType:NSBitmapImageFileTypePNG
                              properties:@{}] writeToFile:[dir stringByAppendingPathComponent:name]
                                               atomically:YES];
      }
  }
  return 0;
}
