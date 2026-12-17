#import <Cocoa/Cocoa.h>
#import <IOKit/ps/IOPowerSources.h>
#import <dlfcn.h>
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
  if (!self.bar)
    return;
  if (self.undoAudio)
    [self restoreAudio];
  if (self.undoLight)
    [self syncLevel:YES value:self.oldLight];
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
- (void)applicationDidFinishLaunching:(NSNotification *)n {
  presence = dlsym(RTLD_DEFAULT, "DFRElementSetControlStripPresenceForIdentifier");
  closeBox = dlsym(RTLD_DEFAULT, "DFRSystemModalShowsCloseBoxWhenFrontMost");
  if (!presence || !closeBox ||
      ![NSTouchBar respondsToSelector:@selector(presentSystemModalTouchBar:
                                                                 placement:systemTrayItemIdentifier:)]) {
    [NSApp terminate:nil];
    return;
  }
  self.status = [NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
  NSImage *logo = [NSImage imageWithSystemSymbolName:@"rectangle.split.3x1"
                            accessibilityDescription:@"RibbonBar"];
  self.status.button.image = logo;
  NSMenu *menu = [NSMenu new];
  for (NSString *label in
       @[ @"Show RibbonBar", @"Mirror & Keyboard…", @"Safe Mode", @"Stop Automations", @"Quit RibbonBar" ]) {
    SEL op = [label hasPrefix:@"Quit"]     ? @selector(terminate:)
             : [label hasPrefix:@"Mirror"] ? @selector(mirrorOpen)
             : [label hasPrefix:@"Safe"]   ? @selector(safeStart)
             : [label hasPrefix:@"Stop"]   ? @selector(stopAll)
                                           : @selector(show);
    [menu addItemWithTitle:label action:op keyEquivalent:@""].target =
        [label hasPrefix:@"Quit"] ? (id)NSApp : self;
  }
  [menu insertItemWithTitle:@"Customize RibbonBar…" action:@selector(studioOpen) keyEquivalent:@"" atIndex:0]
      .target = self;
  [menu insertItemWithTitle:@"Setup & Tools…" action:@selector(startTools) keyEquivalent:@"" atIndex:1]
      .target = self;
  self.status.menu = menu;
  [self watchBar:menu];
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
    [NSApplication sharedApplication];
    Ribbon *r = [Ribbon new];
    NSApp.delegate = r;
    [NSApp run];
    (void)r;
  }
  return 0;
}
