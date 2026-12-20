#import <Cocoa/Cocoa.h>
#import <IOKit/ps/IOPowerSources.h>
#import <dlfcn.h>
#import <sys/file.h>
#import <fcntl.h>
#import <unistd.h>
// Both the LaunchAgent and Finder can launch the app. A kernel lock also handles simultaneous starts.
static int ribbonOwner(NSString *file) {
  int fd = open(file.fileSystemRepresentation, O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
  if (fd < 0)
    return -1;
  if (flock(fd, LOCK_EX | LOCK_NB) == 0)
    return fd;
  close(fd);
  return -1;
}
@interface NSTouchBar (Modal)
+ (void)presentSystemModalTouchBar:(NSTouchBar *)bar
                         placement:(long)p
          systemTrayItemIdentifier:(NSString *)key;
+ (void)dismissSystemModalTouchBar:(NSTouchBar *)bar;
@end
@interface NSTouchBarItem (Tray)
+ (void)addSystemTrayItem:(NSTouchBarItem *)item;
+ (void)removeSystemTrayItem:(NSTouchBarItem *)item;
@end
static NSString *key = @"local.ribbonbar.RibbonBar.tray";
static void (*presence)(CFStringRef, BOOL);
static void (*closeBox)(BOOL);
@interface Ribbon : NSObject <NSApplicationDelegate>
@property NSStatusItem *status;
@property NSTouchBar *bar;
@property NSCustomTouchBarItem *tray;
@property NSButton *clock;
@property NSButton *battery;

@property NSDateFormatter *fmt;
@end
#import "engine.h"
- (void)tick {
  self.clock.title = [self.fmt stringFromDate:NSDate.date];
  CFTypeRef info = IOPSCopyPowerSourcesInfo();
  if (!info)
    return;
  NSArray *list = CFBridgingRelease(IOPSCopyPowerSourcesList(info));
  for (id ps in list) {
    NSDictionary *d = (__bridge NSDictionary *)IOPSGetPowerSourceDescription(info, (__bridge CFTypeRef)ps);
    if (d[@"Current Capacity"] && [d[@"Max Capacity"] doubleValue] > 0) {
      self.battery.title = [NSString stringWithFormat:@"%.0f%%", 100 * [d[@"Current Capacity"] doubleValue] /
                                                                     [d[@"Max Capacity"] doubleValue]];
      break;
    }
  }
  CFRelease(info);
}
- (void)show {
  self.visible = YES;
  closeBox(NO);
  [NSTouchBar presentSystemModalTouchBar:self.bar placement:1 systemTrayItemIdentifier:key];
}
- (void)hide {
  self.visible = NO;
  [NSTouchBar dismissSystemModalTouchBar:self.bar];
  closeBox(YES);
}
- (void)applicationWillTerminate:(NSNotification *)n {
  [self layoutReady];
  if (!self.bar)
    return;
  [self endTransient];
  [self hide];
  presence((__bridge CFStringRef)key, NO);
  [NSTouchBarItem removeSystemTrayItem:self.tray];
}
- (void)tap:(NSButton *)b {
  NSInteger i = b.tag;
  if (i < 7 || i > 14)
    return;
  int keys[] = {18, 16, 17, 3, 2, 7, 0, 1};
  int k = keys[i - 7];
  for (int down = 1; down >= 0; down--) {
    NSEvent *e = [NSEvent otherEventWithType:NSEventTypeSystemDefined
                                    location:NSZeroPoint
                               modifierFlags:down ? 0xa00 : 0xb00
                                   timestamp:NSProcessInfo.processInfo.systemUptime
                                windowNumber:0
                                     context:nil
                                     subtype:8
                                       data1:(k << 16) | (down ? 0xa00 : 0xb00)data2:-1];
    CGEventRef event = e.CGEvent;
    if (event)
      CGEventPost(kCGHIDEventTap, event);
  }
}
- (void)reopenExisting:(NSNotification *)note {
  if (!self.bar || self.resting || [self busyBar])
    return;
  if ([note.object isEqual:@"studio"])
    [self studioOpen];
  else if (!self.repairPaused && !self.bar.visible && now() - self.lastRepair > 3)
    [self repairManually];
}
- (void)applicationDidFinishLaunching:(NSNotification *)n {
  [NSDistributedNotificationCenter.defaultCenter addObserver:self
                                                    selector:@selector(reopenExisting:)
                                                        name:@"local.ribbonbar.RibbonBar.reopen"
                                                      object:nil];
  presence = dlsym(RTLD_DEFAULT, "DFRElementSetControlStripPresenceForIdentifier");
  closeBox = dlsym(RTLD_DEFAULT, "DFRSystemModalShowsCloseBoxWhenFrontMost");
  self.status = [NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
  NSImage *logo = [NSImage imageWithSystemSymbolName:@"rectangle.split.3x1"
                            accessibilityDescription:@"RibbonBar"];
  self.status.button.image = logo;
  NSMenu *menu = [NSMenu new];
  if (!rbModalAvailable()) {
    [menu addItemWithTitle:@"macOS Touch Bar interface unavailable" action:nil keyEquivalent:@""];
    [menu addItemWithTitle:@"Quit RibbonBar" action:@selector(terminate:) keyEquivalent:@""].target = NSApp;
    self.status.menu = menu;
    return;
  }
  [menu addItemWithTitle:@"Show RibbonBar" action:@selector(show) keyEquivalent:@""].target = self;
  [menu addItemWithTitle:@"Quit RibbonBar" action:@selector(terminate:) keyEquivalent:@""].target = NSApp;
  [menu insertItemWithTitle:@"Customize RibbonBar…" action:@selector(studioOpen) keyEquivalent:@"" atIndex:0]
      .target = self;
  self.status.menu = menu;
  [self watchBar:menu];
  [self registerSmart];
  self.tray = [[NSCustomTouchBarItem alloc] initWithIdentifier:key];
  self.tray.view = [NSButton buttonWithImage:logo target:self action:@selector(show)];
  [NSTouchBarItem addSystemTrayItem:self.tray];
  presence((__bridge CFStringRef)key, YES);
  self.fmt = [NSDateFormatter new];
  self.fmt.dateFormat = @"HH:mm";
  [self startUI];
  NSCustomTouchBarItem *strip =
      [[NSCustomTouchBarItem alloc] initWithIdentifier:@"local.ribbonbar.RibbonBar.strip"];
  strip.view = self.row;
  self.bar = [NSTouchBar new];
  self.bar.templateItems = [NSSet setWithObject:strip];
  self.bar.defaultItemIdentifiers = @[ strip.identifier ];
  [self performSelector:@selector(show) withObject:nil afterDelay:.4];
  if ([NSProcessInfo.processInfo.arguments containsObject:@"--studio"])
    [self performSelector:@selector(studioOpen) withObject:nil afterDelay:1];
}
@end int main() {
  @autoreleasepool {
    NSError *error = nil;
    if (![NSFileManager.defaultManager createDirectoryAtPath:root()
                                 withIntermediateDirectories:YES
                                                  attributes:nil
                                                       error:&error]) {
      NSLog(@"Cannot open RibbonBar settings directory: %@", error.localizedDescription);
      return 1;
    }
    int owner = ribbonOwner(path(@"instance.lock"));
    if (owner < 0) {
      BOOL studio = [NSProcessInfo.processInfo.arguments containsObject:@"--studio"];
      [NSDistributedNotificationCenter.defaultCenter postNotificationName:@"local.ribbonbar.RibbonBar.reopen"
                                                                   object:studio ? @"studio" : @"show"
                                                                 userInfo:nil
                                                       deliverImmediately:YES];
      return 0;
    }
    [NSApplication sharedApplication];
    Ribbon *r = [Ribbon new];
    NSApp.delegate = r;
    [NSApp run];
    (void)r;
    close(owner);
  }
  return 0;
}
