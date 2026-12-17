- (BOOL)approve:(NSString *)title text:(NSString *)text button:(NSString *)button {
  [NSApp activateIgnoringOtherApps:YES];
  NSAlert *a = [NSAlert new];
  a.messageText = title;
  a.informativeText = text;
  [a addButtonWithTitle:button];
  [a addButtonWithTitle:@"Cancel"];
  return [a runModal] == NSAlertFirstButtonReturn;
}
- (void)fileActions:(NSString *)u {
  NSOpenPanel *panel = NSOpenPanel.openPanel;
  [NSApp activateIgnoringOtherApps:YES];
  if (EQ(@"folderBar")) {
    [self go:@"Favorites"];
    return;
  }
  if (EQ(@"openFavorite")) {
    NSArray *dirs = [DB arrayForKey:@"dirs"];
    NSUInteger n = [self.runtime[@"favorite"] unsignedIntegerValue];
    if (n < dirs.count)
      [NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:dirs[n]]];
    else
      [self flash:@"Add a folder first"];
    return;
  }
  if (EQ(@"addDir")) {
    panel.canChooseDirectories = YES;
    panel.canChooseFiles = NO;
    if ([panel runModal] == NSModalResponseOK) {
      NSMutableArray *a = [[DB arrayForKey:@"dirs"] mutableCopy] ?: [NSMutableArray array];
      if (![a containsObject:panel.URL.path])
        [a addObject:panel.URL.path];
      [DB setObject:a forKey:@"dirs"];
      [self go:@"Favorites"];
    }
    return;
  }
  if (EQ(@"pickFiles") || !self.files.count) {
    panel.allowsMultipleSelection = YES;
    panel.canChooseDirectories = NO;
    if ([panel runModal] != NSModalResponseOK)
      return;
    self.files = panel.URLs;
    [self flash:[NSString stringWithFormat:@"%lu selected", self.files.count]];
    if (EQ(@"pickFiles"))
      return;
  }
  if (EQ(@"filesSize")) {
    long long sum = 0;
    for (NSURL *file in self.files) {
      NSNumber *size = nil;
      [file getResourceValue:&size forKey:NSURLFileSizeKey error:nil];
      sum += size.longLongValue;
    }
    [self flash:[NSByteCountFormatter stringFromByteCount:sum countStyle:NSByteCountFormatterCountStyleFile]];
    return;
  }
  if (EQ(@"shelf")) {
    if (!self.shelfWindow) {
      self.shelfWindow = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 320, 165)
                                                     styleMask:3
                                                       backing:2
                                                         defer:NO];
      self.shelfWindow.releasedWhenClosed = NO;
      self.shelfWindow.title = @"Drag files to a destination";
      self.shelfWindow.level = NSFloatingWindowLevel;
      [self.shelfWindow center];
    }
    NSScrollView *scroll = [[NSScrollView alloc] initWithFrame:self.shelfWindow.contentView.bounds];
    scroll.hasVerticalScroller = YES;
    NSView *body = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 300, MAX(165, 32 * self.files.count))];
    int y = 0;
    for (NSURL *f in self.files) {
      NSPathControl *control = [[NSPathControl alloc] initWithFrame:NSMakeRect(5, y, 290, 30)];
      control.URL = f;
      control.pathStyle = NSPathStyleStandard;
      [body addSubview:control];
      y += 32;
    }
    scroll.documentView = body;
    self.shelfWindow.contentView = scroll;
    [self.shelfWindow makeKeyAndOrderFront:nil];
    return;
  }
  BOOL rename = EQ(@"rename");
  NSString *prefix = nil;
  NSURL *dest = nil;
  if (rename) {
    prefix = [self ask:@"Base name • numbers will be appended"];
    if (!prefix.length || [prefix containsString:@"/"])
      return;
  } else {
    if (EQ(@"lastFolder") && [DB stringForKey:@"dest"])
      dest = [NSURL fileURLWithPath:[DB stringForKey:@"dest"]];
    else {
      NSOpenPanel *pick = NSOpenPanel.openPanel;
      pick.canChooseDirectories = YES;
      pick.canChooseFiles = NO;
      if ([pick runModal] != NSModalResponseOK)
        return;
      dest = pick.URL;
    }
  }
  if (self.files.count > 25) {
    [self flash:@"Choose at most 25 files"];
    return;
  }
  NSMutableArray *targets = [NSMutableArray array];
  NSMutableString *summary = [NSMutableString string];
  for (NSURL *src in self.files) {
    NSString *name = src.lastPathComponent;
    if (rename) {
      name = [NSString stringWithFormat:@"%@-%03lu", prefix, targets.count + 1];
      if (src.pathExtension.length)
        name = [name stringByAppendingPathExtension:src.pathExtension];
    }
    NSURL *out = [(dest ?: src.URLByDeletingLastPathComponent) URLByAppendingPathComponent:name];
    if ([targets containsObject:out] || [NSFileManager.defaultManager fileExistsAtPath:out.path]) {
      [self report:out.path title:@"Destination already exists"];
      return;
    }
    [targets addObject:out];
    [summary appendFormat:@"%@ → %@\n", src.lastPathComponent, rename ? name : out.path];
  }
  if (![self approve:rename ? @"Review file names" : @"Review destinations"
                text:summary
              button:rename ? @"Rename" : @"Move"])
    return;
  NSMutableArray *actual = [self.files mutableCopy];
  NSUInteger i = 0;
  for (NSURL *src in self.files) {
    NSError *e = nil;
    if (![NSFileManager.defaultManager moveItemAtURL:src toURL:targets[i] error:&e]) {
      [self report:e.localizedDescription title:[NSString stringWithFormat:@"Stopped after %lu files", i]];
      break;
    }
    actual[i] = targets[i];
    i++;
  }
  self.files = actual;
  if (dest && i)
    [DB setObject:dest.path forKey:@"dest"];
  if (i == targets.count)
    [self flash:@"✓ Files updated"];
}
- (double)trackLength {
  double s = CMTimeGetSeconds(self.player.currentItem.duration);
  return isfinite(s) && s > 0 ? s : 0;
}
- (void)seekTo:(double)t {
  [self.player seekToTime:CMTimeMakeWithSeconds(MAX(0, MIN(t, self.trackLength)), 600)
          toleranceBefore:kCMTimeZero
           toleranceAfter:kCMTimeZero];
}
- (void)chapterTap:(NSButton *)b {
  [self seekTo:b.tag / 1000.];
}
- (void)storyboard {
  AVURLAsset *asset = [AVURLAsset URLAssetWithURL:self.track options:nil];
  NSArray *chapters = [asset chapterMetadataGroupsBestMatchingPreferredLanguages:NSLocale.preferredLanguages];
  NSMutableArray *times = [NSMutableArray array];
  for (AVTimedMetadataGroup *g in chapters)
    [times addObject:@(CMTimeGetSeconds(g.timeRange.start))];
  if (!times.count)
    for (int j = 0; j < 8; j++)
      [times addObject:@(self.trackLength * j / 8)];
  NSStackView *row = [NSStackView new];
  row.orientation = NSUserInterfaceLayoutOrientationHorizontal;
  NSScrollView *scroll = [[NSScrollView alloc] initWithFrame:NSMakeRect(0, 0, 720, 94)];
  scroll.hasHorizontalScroller = YES;
  NSWindow *window = [[NSWindow alloc] initWithContentRect:scroll.frame styleMask:3 backing:2 defer:NO];
  window.releasedWhenClosed = NO;
  window.title = chapters.count ? @"Video chapters" : @"Timeline • 8 evenly spaced frames";
  self.runtime[@"story"] = window;
  AVAssetImageGenerator *gen = [AVAssetImageGenerator assetImageGeneratorWithAsset:asset];
  gen.maximumSize = NSMakeSize(190, 100);
  gen.appliesPreferredTrackTransform = YES;
  for (NSNumber *n in times) {
    double t = n.doubleValue;
    NSButton *b = [NSButton buttonWithTitle:duration(t) target:self action:@selector(chapterTap:)];
    b.tag = round(t * 1000);
    b.imagePosition = NSImageAbove;
    [b.widthAnchor constraintEqualToConstant:108].active = YES;
    [b.heightAnchor constraintEqualToConstant:76].active = YES;
    [row addArrangedSubview:b];
    [gen generateCGImageAsynchronouslyForTime:CMTimeMakeWithSeconds(t, 600)
                            completionHandler:^(CGImageRef img, CMTime time, NSError *err) {
                              if (img) {
                                NSImage *pic = [[NSImage alloc] initWithCGImage:img size:NSMakeSize(90, 46)];
                                dispatch_async(dispatch_get_main_queue(), ^{
                                  b.image = pic;
                                });
                              }
                            }];
  }
  row.frame = NSMakeRect(0, 0, times.count * 116, 76);
  scroll.documentView = row;
  window.contentView = scroll;
  [window center];
  [window makeKeyAndOrderFront:nil];
}
- (void)mediaActions:(NSString *)u {
  if (EQ(@"openTrack")) {
    NSOpenPanel *p = NSOpenPanel.openPanel;
    p.allowedContentTypes = @[ UTTypeAudio, UTTypeMovie ];
    [NSApp activateIgnoringOtherApps:YES];
    if ([p runModal] != NSModalResponseOK)
      return;
    [self.player pause];
    self.track = p.URL;
    self.player = [AVPlayer playerWithURL:self.track];
    self.looping = NO;
    self.mediaA = 0;
    self.mediaB = 0;
    self.mediaZoom = 1;
    if (!self.stage) {
      self.stage = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 640, 360)
                                               styleMask:15
                                                 backing:2
                                                   defer:NO];
      self.stage.releasedWhenClosed = NO;
      [self.stage center];
      self.video = [[AVPlayerView alloc] initWithFrame:self.stage.contentView.bounds];
      self.stage.contentView = self.video;
      self.stage.title = @"RibbonBar Media";
    }
    self.video.player = self.player;
    [self.stage makeKeyAndOrderFront:nil];
    [self render];
    return;
  }
  if (!self.trackLength) {
    [self flash:@"Open a local track first"];
    return;
  }
  double t = CMTimeGetSeconds(self.player.currentTime);
  if (EQ(@"localPlay")) {
    if (self.player.rate) {
      [self.player pause];
      self.runtime[@"localSource"] = @NO;
    } else {
      [self.player play];
      self.runtime[@"localSource"] = @YES;
    }
  }
  if (EQ(@"zoom")) {
    self.mediaZoom = self.mediaZoom >= 8 ? 1 : self.mediaZoom * 2;
    self.runtime[@"center"] = @(t);
    [self flash:[NSString stringWithFormat:@"%.0f× timeline", self.mediaZoom]];
  }
  NSString *token = [@"playhead." stringByAppendingString:self.track.path];
  if (EQ(@"mark")) {
    [DB setDouble:t forKey:token];
    [self flash:duration(t)];
  }
  if (EQ(@"jumpMark"))
    [self seekTo:[DB doubleForKey:token]];
  if (EQ(@"loopA")) {
    self.mediaA = t;
    self.looping = NO;
    self.mediaB = self.trackLength;
    [self go:@"Markers"];
  }
  if (EQ(@"loopB")) {
    self.mediaB = t;
    self.looping = NO;
    [self go:@"Markers"];
  }
  if (EQ(@"repeatClip")) {
    if (self.mediaB - self.mediaA < .2) {
      self.mediaB = self.trackLength;
      [self go:@"Markers"];
      return;
    }
    self.looping = !self.looping;
    if (self.looping) {
      [self seekTo:self.mediaA];
      [self.player play];
    }
    [self flash:self.looping ? @"Loop on" : @"Loop off"];
  }
  if (EQ(@"slow")) {
    float r = self.player.rate;
    self.player.rate = r == .5 ? .75 : r == .75 ? 1 : .5;
    [self flash:[NSString stringWithFormat:@"%.2g×", self.player.rate]];
  }
  if (EQ(@"film"))
    [self storyboard];
  if (EQ(@"artwork")) {
    for (AVMetadataItem *item in self.player.currentItem.asset.commonMetadata)
      if ([item.commonKey isEqual:AVMetadataCommonKeyArtwork] && item.dataValue) {
        NSImage *img = [[NSImage alloc] initWithData:item.dataValue];
        if (!img)
          continue;
        NSBitmapImageRep *rep = [NSBitmapImageRep imageRepWithData:img.TIFFRepresentation];
        NSColor *color = [rep colorAtX:rep.pixelsWide / 2 y:rep.pixelsHigh / 2];
        if (color) {
          [self saveColor:color];
          return;
        }
      }
    [self flash:@"No embedded artwork"];
  }
}
- (void)saveColor:(NSColor *)color {
  NSColor *q = [color colorUsingColorSpace:NSColorSpace.sRGBColorSpace];
  if (!q)
    return;
  NSString *hex =
      [NSString stringWithFormat:@"%02X%02X%02X", (int)round(q.redComponent * 255),
                                 (int)round(q.greenComponent * 255), (int)round(q.blueComponent * 255)];
  NSMutableArray *saved = [[DB arrayForKey:@"swatches"] mutableCopy] ?: [NSMutableArray array];
  [saved removeObject:hex];
  [saved insertObject:hex atIndex:0];
  if (saved.count > 12)
    [saved removeLastObject];
  [DB setObject:saved forKey:@"swatches"];
  self.accent = q;
  [self render];
  [self flash:[@"#" stringByAppendingString:hex]];
}
- (void)colorActions:(NSString *)u {
  if (EQ(@"beatPad")) {
    [self go:@"Rhythm"];
    return;
  }
  if (EQ(@"picker")) {
    NSColorSampler *sampler = [NSColorSampler new];
    self.runtime[@"sampler"] = sampler;
    [sampler showSamplerWithSelectionHandler:^(NSColor *color) {
      if (color)
        [self saveColor:color];
    }];
    return;
  }
  if (EQ(@"palette")) {
    NSArray *a = [DB arrayForKey:@"swatches"];
    if (!a.count) {
      [self flash:@"Sample colors first"];
      return;
    }
    NSAlert *alert = [NSAlert new];
    alert.messageText = @"Pick a saved accent";
    NSPopUpButton *box = [[NSPopUpButton alloc] initWithFrame:NSMakeRect(0, 0, 210, 28) pullsDown:NO];
    [box addItemsWithTitles:a];
    alert.accessoryView = box;
    [alert addButtonWithTitle:@"Apply"];
    [alert addButtonWithTitle:@"Reset"];
    [alert addButtonWithTitle:@"Cancel"];
    NSInteger result = [alert runModal];
    if (result == NSAlertFirstButtonReturn) {
      self.accent = rgb(box.titleOfSelectedItem);
      [self copyValue:[@"#" stringByAppendingString:box.titleOfSelectedItem]];
    } else if (result == NSAlertSecondButtonReturn)
      self.accent = nil;
    [self render];
    return;
  }
  [self openSection:@"Color"];
}
