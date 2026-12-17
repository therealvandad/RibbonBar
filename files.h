- (void)filesPanel {
  NSAppleScript *script = [[NSAppleScript alloc]
      initWithSource:
          @"tell application \"Finder\"\nset paths to {}\nrepeat with a in selection\nset end of paths to "
          @"POSIX path of (a as alias)\nend repeat\nif (count of paths) is 0 then set end of paths to POSIX "
          @"path of (target of front Finder window as alias)\nreturn paths\nend tell"];
  NSDictionary *err = nil;
  NSAppleEventDescriptor *result = [script executeAndReturnError:&err];
  NSMutableArray *urls = [NSMutableArray array];
  for (int i = 1; i <= result.numberOfItems; i++)
    [urls addObject:[NSURL fileURLWithPath:[result descriptorAtIndex:i].stringValue]];
  if (!urls.count) {
    NSOpenPanel *p = [NSOpenPanel openPanel];
    p.canChooseDirectories = YES;
    p.allowsMultipleSelection = YES;
    if ([p runModal] != NSModalResponseOK)
      return;
    [urls addObjectsFromArray:p.URLs];
  }
  NSURL *first = urls.firstObject;
  RBWeak;
  [self strip:@"Finder"
        items:@[ @"Parents", @"Quick Look", @"ZIP info", @"Copy paths", @"Info", @"Reveal", @"Sort" ]
      handler:^(NSInteger i, double x, NSInteger phase) {
        RBStrong;
        if (!i) {
          NSMutableArray *parents = [NSMutableArray array];
          NSURL *url = first.hasDirectoryPath ? first : first.URLByDeletingLastPathComponent;
          while (url.path.length > 1) {
            [parents insertObject:url atIndex:0];
            url = url.URLByDeletingLastPathComponent;
          }
          [parents insertObject:[NSURL fileURLWithPath:@"/"] atIndex:0];
          [s folders:parents end:parents.count];
        }
        if (i == 1)
          [s film:urls start:0];
        if (i == 2)
          [s archive:first];
        if (i == 3)
          [s copyValue:[[urls valueForKey:@"path"] componentsJoinedByString:@"\n"]];
        if (i == 4) {
          NSDictionary *attr = [NSFileManager.defaultManager attributesOfItemAtPath:first.path error:nil];
          [s message:[NSString
                         stringWithFormat:@"%@   ·   %@   ·   %@", shortLabel(first.lastPathComponent, 28),
                                          first.pathExtension,
                                          [NSDateFormatter
                                              localizedStringFromDate:attr.fileModificationDate ?: NSDate.date
                                                            dateStyle:NSDateFormatterMediumStyle
                                                            timeStyle:NSDateFormatterShortStyle]]];
        }
        if (i == 5)
          [NSWorkspace.sharedWorkspace activateFileViewerSelectingURLs:urls];
        if (i == 6)
          [s film:[urls sortedArrayUsingComparator:^NSComparisonResult(NSURL *a, NSURL *b) {
               return [a.lastPathComponent localizedStandardCompare:b.lastPathComponent];
             }]
              start:0];
      }];
}
- (void)folders:(NSArray *)folders end:(NSInteger)n {
  NSInteger start = MAX(0, n - 6);
  NSMutableArray *names = [NSMutableArray array];
  if (start)
    [names addObject:@"‹ Earlier"];
  for (NSInteger j = start; j < n; j++)
    [names addObject:[folders[j] lastPathComponent]];
  RBWeak;
  [self strip:@"Finder"
        items:names
      handler:^(NSInteger i, double x, NSInteger p) {
        if (start && !i)
          [owner folders:folders end:start];
        else
          [NSWorkspace.sharedWorkspace openURL:folders[start + i - (start > 0)]];
      }];
}
- (void)film:(NSArray *)urls start:(NSUInteger)start {
  if (!R[@"ql"]) {
    NSWindow *win = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 740, 490)
                                                styleMask:15
                                                  backing:2
                                                    defer:NO];
    win.releasedWhenClosed = NO;
    [win center];
    QLPreviewView *v = [[QLPreviewView alloc] initWithFrame:win.contentView.bounds
                                                      style:QLPreviewViewStyleNormal];
    win.contentView = v;
    R[@"ql"] = win;
  }
  NSWindow *win = R[@"ql"];
  QLPreviewView *v = (id)win.contentView;
  v.previewItem = urls[start];
  [win makeKeyAndOrderFront:nil];
  [NSApp activateIgnoringOtherApps:YES];
  NSMutableArray *items = [NSMutableArray array];
  NSUInteger end = MIN(start + 7, urls.count);
  for (NSUInteger i = start; i < end; i++) {
    NSURL *url = urls[i];
    NSImage *pic = nil;
    if ([@[ @"jpg", @"jpeg", @"png", @"gif", @"heic", @"webp", @"tiff" ]
            containsObject:url.pathExtension.lowercaseString]) {
      CGImageSourceRef src = CGImageSourceCreateWithURL((__bridge CFURLRef)url, NULL);
      if (src) {
        CGImageRef image = CGImageSourceCreateThumbnailAtIndex(
            src, 0, (__bridge CFDictionaryRef) @{
              (id)kCGImageSourceCreateThumbnailFromImageAlways : @YES,
              (id)kCGImageSourceThumbnailMaxPixelSize : @180,
              (id)kCGImageSourceCreateThumbnailWithTransform : @YES
            });
        if (image) {
          pic = [[NSImage alloc] initWithCGImage:image size:NSZeroSize];
          CGImageRelease(image);
        }
        CFRelease(src);
      }
    }
    [items addObject:pic ? @{@"image" : pic, @"alt" : url.lastPathComponent} : url.lastPathComponent];
  }
  if (urls.count > 7)
    [items addObject:@"Next"];
  RBWeak;
  [self strip:@"Finder"
        items:items
      handler:^(NSInteger i, double x, NSInteger phase) {
        if (start + i >= end)
          [owner film:urls start:end >= urls.count ? 0 : end];
        else
          v.previewItem = urls[start + i];
      }];
}
- (void)archive:(NSURL *)url {
  if (![url.pathExtension.lowercaseString isEqual:@"zip"]) {
    [self message:@"Select a ZIP archive in Finder first."];
    return;
  }
  [self message:@"Reading ZIP directory…"];
  dispatch_async(dispatch_get_global_queue(0, 0), ^{
    NSTask *task = [NSTask new];
    task.launchPath = @"/usr/bin/unzip";
    task.arguments = @[ @"-Z1", url.path ];
    NSPipe *pipe = [NSPipe pipe];
    task.standardOutput = pipe;
    task.standardError = NSFileHandle.fileHandleWithNullDevice;
    if (![task launchAndReturnError:nil])
      return;
    NSData *data = [pipe.fileHandleForReading readDataOfLength:2097152];
    [pipe.fileHandleForReading closeFile];
    [task waitUntilExit];
    NSArray *lines = [[[NSString alloc] initWithData:data encoding:4] componentsSeparatedByString:@"\n"];
    NSMutableSet *roots = [NSMutableSet set];
    int n = 0;
    for (NSString *line in lines)
      if (line.length) {
        [roots addObject:[line componentsSeparatedByString:@"/"].firstObject];
        n++;
      }
    NSString *summary =
        task.terminationStatus || !n || data.length >= 2097152
            ? @"Cannot read ZIP directory or index is too large"
            : [NSString stringWithFormat:@"%d entries   ·   %@", n,
                                         roots.count == 1 ? roots.anyObject : @"Multiple top-level items"];
    dispatch_async(dispatch_get_main_queue(), ^{
      if ([R[@"surface"] isEqual:@"Notice"])
        [self message:summary];
    });
  });
}
- (void)capturePanel {
  NSArray *ratios = @[ @"16:9", @"1:1", @"9:16", @"4:3", @"Free" ];
  RBWeak;
  [self strip:@"Capture"
        items:ratios
      handler:^(NSInteger i, double x, NSInteger p) {
        RBStrong;
        [s takeShot:i];
      }];
}
- (void)takeShot:(NSInteger)ratio {
  NSRect f = NSScreen.screens.firstObject.frame;
  double ratios[] = {16. / 9, 1, 9. / 16, 4. / 3};
  NSURL *url = [[NSURL fileURLWithPath:[NSHomeDirectory() stringByAppendingPathComponent:@"Desktop"]]
      URLByAppendingPathComponent:[NSString stringWithFormat:@"Ribbon-%@.png", NSUUID.UUID.UUIDString]];
  NSTask *task = [NSTask new];
  task.launchPath = @"/usr/sbin/screencapture";
  if (ratio < 4) {
    double aspect = ratios[ratio],
           w = MIN(f.size.width, f.size.height * aspect) * [OPTIONS[@"frame"] doubleValue] / 100,
           h = w / aspect;
    NSPoint mouse = NSEvent.mouseLocation;
    int left = MAX(0, MIN(f.size.width - w, mouse.x - w / 2)),
        top = MAX(0, MIN(f.size.height - h, f.size.height - mouse.y - h / 2));
    task.arguments =
        @[ @"-x", [NSString stringWithFormat:@"-R%d,%d,%d,%d", left, top, (int)w, (int)h], url.path ];
  } else
    task.arguments = @[ @"-i", @"-x", url.path ];
  task.terminationHandler = ^(NSTask *task) {
    dispatch_async(dispatch_get_main_queue(), ^{
      if (task.terminationStatus || ![NSFileManager.defaultManager fileExistsAtPath:url.path]) {
        [self flash:@"No capture"];
        return;
      }
      NSImage *pic = [[NSImage alloc] initWithContentsOfURL:url];
      if (!pic)
        return;
      RBWeak;
      [self strip:@"Capture"
            items:@[ @{@"image" : pic}, @"Copy", @"Annotate", @"Reveal", @"Copy path" ]
          handler:^(NSInteger i, double x, NSInteger p) {
            RBStrong;
            if (i == 0 || i == 2) {
              NSWorkspace *ws = NSWorkspace.sharedWorkspace;
              NSURL *app = [ws URLForApplicationWithBundleIdentifier:@"com.apple.Preview"];
              if (app)
                [ws openURLs:@[ url ]
                    withApplicationAtURL:app
                           configuration:NSWorkspaceOpenConfiguration.configuration
                       completionHandler:nil];
            }
            if (i == 1) {
              [NSPasteboard.generalPasteboard clearContents];
              [NSPasteboard.generalPasteboard writeObjects:@[ pic ]];
            }
            if (i == 3)
              [NSWorkspace.sharedWorkspace activateFileViewerSelectingURLs:@[ url ]];
            if (i == 4)
              [s copyValue:url.path];
          }];
      id first = self.row.subviews.firstObject;
      dispatch_after(dispatch_time(DISPATCH_TIME_NOW, [OPTIONS[@"shotTime"] intValue] * NSEC_PER_SEC),
                     dispatch_get_main_queue(), ^{
                       if (self.row.subviews.firstObject == first)
                         [self baseStrip];
                     });
    });
  };
  [task launchAndReturnError:nil];
}
