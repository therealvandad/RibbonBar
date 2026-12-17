#import <AVFoundation/AVFoundation.h>
#import <Quartz/Quartz.h>
static id rbAttr(id ax, NSString *name) {
  if (!ax)
    return nil;
  CFTypeRef v = NULL;
  AXUIElementCopyAttributeValue((__bridge AXUIElementRef)ax, (__bridge CFStringRef)name, &v);
  return CFBridgingRelease(v);
}
static NSArray *rbWindows(NSRunningApplication *app) {
  if (!app)
    return @[];
  id ax = CFBridgingRelease(AXUIElementCreateApplication(app.processIdentifier));
  NSMutableArray *out = [NSMutableArray array];
  for (id w in rbAttr(ax, @"AXWindows"))
    if ([rbAttr(w, @"AXSubrole") isEqual:@"AXStandardWindow"] && ![rbAttr(w, @"AXMinimized") boolValue])
      [out addObject:w];
  return out;
}
static CGRect rbRect(id w) {
  CGRect f = CGRectZero;
  id pos = rbAttr(w, @"AXPosition"), size = rbAttr(w, @"AXSize");
  if (pos)
    AXValueGetValue((__bridge AXValueRef)pos, kAXValueCGPointType, &f.origin);
  if (size)
    AXValueGetValue((__bridge AXValueRef)size, kAXValueCGSizeType, &f.size);
  return f;
}
static BOOL rbPlace(id w, CGRect f) {
  if (!w || CGRectIsEmpty(f))
    return NO;
  AXValueRef a = AXValueCreate(kAXValueCGPointType, &f.origin),
             b = AXValueCreate(kAXValueCGSizeType, &f.size);
  AXUIElementRef e = (__bridge AXUIElementRef)w;
  AXUIElementSetAttributeValue(e, kAXSizeAttribute, b);
  AXError x = AXUIElementSetAttributeValue(e, kAXPositionAttribute, a),
          y = AXUIElementSetAttributeValue(e, kAXSizeAttribute, b);
  CFRelease(a);
  CFRelease(b);
  return !x && !y;
}
static void rbRaise(id w) {
  if (!w)
    return;
  AXUIElementRef e = (__bridge AXUIElementRef)w;
  pid_t pid;
  if (!AXUIElementGetPid(e, &pid))
    [[NSRunningApplication runningApplicationWithProcessIdentifier:pid] activateWithOptions:0];
  AXUIElementPerformAction(e, kAXRaiseAction);
}
static NSArray *allWindows(void) {
  NSMutableArray *out = [NSMutableArray array];
  for (NSRunningApplication *app in NSWorkspace.sharedWorkspace.runningApplications)
    if (app.activationPolicy == NSApplicationActivationPolicyRegular && !app.hidden)
      [out addObjectsFromArray:rbWindows(app)];
  return out;
}
static NSImage *windowMap(CGRect f) {
  CGRect desk = NSScreen.screens.firstObject.frame;
  return [NSImage
       imageWithSize:NSMakeSize(140, 28)
             flipped:YES
      drawingHandler:^BOOL(NSRect r) {
        [[NSColor colorWithWhite:.2 alpha:1] setFill];
        NSRectFill(NSMakeRect(43, 1, 54, 26));
        [rgb(@"9FDFF3") setFill];
        NSRectFill(NSMakeRect(43 + 54 * f.origin.x / desk.size.width, 1 + 26 * f.origin.y / desk.size.height,
                              54 * f.size.width / desk.size.width, 26 * f.size.height / desk.size.height));
        return YES;
      }];
}
static NSInteger scriptVolume(NSString *app, NSInteger value) {
  if (![NSRunningApplication runningApplicationsWithBundleIdentifier:[app isEqual:@"Music"]
                                                                         ? @"com.apple.Music"
                                                                         : @"com.spotify.client"]
           .count)
    return -1;
  NSString *cmd =
      value < 0 ? @"get sound volume" : [NSString stringWithFormat:@"set sound volume to %ld", (long)value];
  NSDictionary *error = nil;
  NSAppleEventDescriptor *d = [[[NSAppleScript alloc]
      initWithSource:[NSString stringWithFormat:@"tell application \"%@\" to %@", app, cmd]]
      executeAndReturnError:&error];
  return error || !d ? -1 : d.int32Value;
}
