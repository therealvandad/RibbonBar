#import <Cocoa/Cocoa.h>

static NSString *const identifier = @"local.ribbonbar.RibbonBar";
static NSFileManager *files;
static NSString *join(NSString *folder, NSString *name) {
  return [folder stringByAppendingPathComponent:name];
}
static BOOL reject(NSError **err, NSString *message) {
  *err = [NSError errorWithDomain:@"RibbonBar" code:1 userInfo:@{NSLocalizedDescriptionKey : message}];
  return NO;
}
static BOOL valid(NSString *app) {
  NSDictionary *info = [NSDictionary dictionaryWithContentsOfFile:join(app, @"Contents/Info.plist")];
  if (![info[@"CFBundleIdentifier"] isEqual:identifier] ||
      ![files isExecutableFileAtPath:join(app, @"Contents/MacOS/RibbonBar")])
    return NO;
  if (![files isExecutableFileAtPath:join(app, @"Contents/Helpers/Ask")])
    return NO;
  for (NSString *f in @[
         @"work.html", @"work.js", @"smart.js", @"studio.html", @"default.json", @"optional.json",
         @"gallery/01.png"
       ]) {
    if (![files fileExistsAtPath:join(join(app, @"Contents/Resources"), f)])
      return NO;
  }
  return YES;
}
static BOOL deploy(NSString *payload, NSString *home, BOOL login, NSError **err) {
  NSString *folder = join(home, @"Applications"), *app = join(folder, @"RibbonBar.app"),
           *agents = join(home, @"Library/LaunchAgents");
  NSString *plist = join(agents, [identifier stringByAppendingString:@".plist"]);
  if (!valid(payload))
    return reject(err, @"This installer is incomplete. Download a fresh copy.");
  BOOL existing = [files fileExistsAtPath:app];
  if (existing &&
      ![[NSDictionary dictionaryWithContentsOfFile:join(app, @"Contents/Info.plist")][@"CFBundleIdentifier"]
          isEqual:identifier])
    return reject(
        err, @"Another edition of RibbonBar is installed. Move it aside before installing this edition.");
  if (![files createDirectoryAtPath:folder withIntermediateDirectories:YES attributes:nil error:err])
    return NO;
  if (login && ![files createDirectoryAtPath:agents withIntermediateDirectories:YES attributes:nil error:err])
    return NO;
  NSString *stage = join(folder, [NSString stringWithFormat:@".RibbonBar-%@.app", NSUUID.UUID.UUIDString]);
  NSString *backup =
      join(folder, [NSString stringWithFormat:@".RibbonBar-backup-%@.app", NSUUID.UUID.UUIDString]);
  if (![files copyItemAtPath:payload toPath:stage error:err])
    return NO;
  if (!valid(stage)) {
    [files removeItemAtPath:stage error:nil];
    return reject(err, @"The staged copy failed verification.");
  }
  if (existing && ![files moveItemAtPath:app toPath:backup error:err]) {
    [files removeItemAtPath:stage error:nil];
    return NO;
  }
  BOOL moved = [files moveItemAtPath:stage toPath:app error:err];
  BOOL success = moved;
  if (success && login && ![files fileExistsAtPath:plist]) {
    NSDictionary *job = @{
      @"Label" : identifier,
      @"ProgramArguments" : @[ join(app, @"Contents/MacOS/RibbonBar") ],
      @"RunAtLoad" : @YES,
      @"KeepAlive" : @{@"SuccessfulExit" : @NO},
      @"ThrottleInterval" : @20,
      @"LimitLoadToSessionType" : @"Aqua",
      @"ProcessType" : @"Interactive"
    };
    NSData *data = [NSPropertyListSerialization dataWithPropertyList:job
                                                              format:NSPropertyListXMLFormat_v1_0
                                                             options:0
                                                               error:err];
    success = data && [data writeToFile:plist options:NSDataWritingAtomic error:err];
  }
  if (!success) {
    if (moved)
      [files moveItemAtPath:app toPath:stage error:nil];
    if (existing && ![files moveItemAtPath:backup toPath:app error:nil])
      return reject(err, [@"Previous app saved at " stringByAppendingString:backup]);
    [files removeItemAtPath:stage error:nil];
    return NO;
  }
  if (existing)
    [files removeItemAtPath:backup error:nil];
  return YES;
}
#ifndef INSTALL_TEST
static void notice(NSString *title, NSString *msg) {
  NSAlert *a = [NSAlert new];
  a.messageText = title;
  a.informativeText = msg;
  [a runModal];
}
int main() {
  @autoreleasepool {
    [NSApplication sharedApplication];
    [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
    [NSApp activateIgnoringOtherApps:YES];
    files = NSFileManager.defaultManager;
    NSString *home = NSHomeDirectory(), *app = join(home, @"Applications/RibbonBar.app");
    BOOL update = [files fileExistsAtPath:app];
    BOOL login = [files fileExistsAtPath:join(home, @"Library/LaunchAgents/local.ribbonbar.RibbonBar.plist")];
    NSString *payload = join(NSBundle.mainBundle.bundlePath, @"Contents/Helpers/RibbonBar.app");
    NSAlert *a = [NSAlert new];
    a.messageText = update ? @"Update to RibbonBar 4" : @"Install RibbonBar 4";
    a.informativeText =
        @"For a MacBook Pro with a Touch Bar. Installs in your personal Applications folder "
        @"and migrates compatible settings. On-device AI requires Apple silicon and macOS 26 or newer.";
    NSButton *option = [NSButton checkboxWithTitle:login ? @"Login startup already configured"
                                                         : @"Start at login and recover after a crash"
                                            target:nil
                                            action:nil];
    option.state = login ? NSControlStateValueOn : NSControlStateValueOff;
    option.enabled = !login;
    [option sizeToFit];
    a.accessoryView = option;
    [a addButtonWithTitle:update ? @"Update" : @"Install"];
    [a addButtonWithTitle:@"Cancel"];
    if ([a runModal] != NSAlertFirstButtonReturn)
      return 0;
    if ([NSRunningApplication runningApplicationsWithBundleIdentifier:identifier].count) {
      notice(@"Quit RibbonBar first", @"Choose Quit RibbonBar in its menu, then reopen this installer.");
      return 1;
    }
    NSError *error = nil;
    if (!deploy(payload, home, option.state == NSControlStateValueOn, &error)) {
      notice(@"Installation stopped", error.localizedDescription);
      return 1;
    }
    NSAlert *done = [NSAlert new];
    done.messageText = @"RibbonBar 4 is ready";
    done.informativeText = @"Look for the divided rectangle in the menu bar. Choose Customize RibbonBar to "
                           @"adjust the canvas in Appearance and AI controls in Behavior. Login changes take "
                           @"effect at the next sign-in.";
    [done addButtonWithTitle:@"Open RibbonBar"];
    [done addButtonWithTitle:@"Done"];
    if ([done runModal] == NSAlertFirstButtonReturn &&
        ![NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:app]])
      notice(@"Open RibbonBar manually", app);
    return 0;
  }
}
#endif
