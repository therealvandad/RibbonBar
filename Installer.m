#import <Cocoa/Cocoa.h>
#import <fcntl.h>
#import <sys/file.h>
#import <unistd.h>

static NSString *const identifier = @"local.ribbonbar.RibbonBar";
static NSFileManager *files;
static NSString *join(NSString *folder, NSString *name) {
  return [folder stringByAppendingPathComponent:name];
}
static BOOL reject(NSError **err, NSString *message) {
  *err = [NSError errorWithDomain:@"RibbonBar" code:1 userInfo:@{NSLocalizedDescriptionKey : message}];
  return NO;
}
static NSString *versionOf(NSString *app) {
  id value = [NSDictionary
      dictionaryWithContentsOfFile:join(app, @"Contents/Info.plist")][@"CFBundleShortVersionString"];
  return [value isKindOfClass:NSString.class] ? value : nil;
}
static BOOL valid(NSString *app) {
  NSDictionary *info = [NSDictionary dictionaryWithContentsOfFile:join(app, @"Contents/Info.plist")];
  if (![info[@"CFBundleIdentifier"] isEqual:identifier] ||
      ![info[@"CFBundleExecutable"] isEqual:@"RibbonBar"] || ![versionOf(app) length] ||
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
  // Check sealed resources and nested helpers as well as file presence. The release is ad-hoc signed.
  NSTask *check = [NSTask new];
  check.executableURL = [NSURL fileURLWithPath:@"/usr/bin/codesign"];
  check.arguments = @[ @"--verify", @"--deep", @"--strict", app ];
  check.standardError = NSFileHandle.fileHandleWithNullDevice;
  if (![check launchAndReturnError:nil])
    return NO;
  [check waitUntilExit];
  return check.terminationStatus == 0;
}
static BOOL replaceApp(NSString *payload, NSString *home, BOOL login, NSError **err) {
  NSString *folder = join(home, @"Applications"), *app = join(folder, @"RibbonBar.app"),
           *agents = join(home, @"Library/LaunchAgents");
  NSString *plist = join(agents, [identifier stringByAppendingString:@".plist"]);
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
  if (![files copyItemAtPath:payload toPath:stage error:err]) {
    [files removeItemAtPath:stage error:nil];
    return NO;
  }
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
static BOOL deploy(NSString *payload, NSString *home, BOOL login, NSError **err) {
  if (!valid(payload))
    return reject(err, @"The installer did not pass verification. Download a fresh copy.");
  // Match the app's single-instance lock. A second installer or a relaunch cannot race the swap.
  NSString *support = join(home, @"Library/Application Support/RibbonBar");
  if (![files createDirectoryAtPath:support withIntermediateDirectories:YES attributes:nil error:err])
    return NO;
  int fd = open(join(support, @"instance.lock").fileSystemRepresentation,
                O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
  if (fd < 0)
    return reject(err, @"Check that your account can write to the RibbonBar folder in Application Support.");
  if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
    close(fd);
    return reject(err, @"RibbonBar or another installation is still running. Close it and try again.");
  }
  BOOL success = replaceApp(payload, home, login, err);
  close(fd);
  return success;
}
#ifndef INSTALL_TEST
static void notice(NSString *title, NSString *msg) {
  NSAlert *a = [NSAlert new];
  a.messageText = title;
  a.informativeText = msg;
  [a runModal];
}
// Only ask the installed copy to exit. Leave unsaved work and applications at other paths under user control.
static BOOL prepareUpdate(NSString *app, NSString *action) {
  BOOL quitRequested = NO;
  while (YES) {
    NSArray *running = [NSRunningApplication runningApplicationsWithBundleIdentifier:identifier];
    if (!running.count)
      return YES;
    NSRunningApplication *current = running.firstObject;
    BOOL canQuit =
        !quitRequested && running.count == 1 &&
        [current.bundleURL.path.stringByResolvingSymlinksInPath isEqual:app.stringByResolvingSymlinksInPath];
    NSAlert *prompt = [NSAlert new];
    prompt.messageText = @"RibbonBar is running";
    prompt.informativeText =
        canQuit ? @"Quitting will discard unsaved drafts and Studio edits. Save your work before continuing."
                : @"Save any drafts and Studio edits. Quit the running copy from its menu bar icon, then "
                  @"choose Retry.";
    NSButton *proceed = [prompt
        addButtonWithTitle:canQuit ? [@"Quit RibbonBar and " stringByAppendingString:action] : @"Retry"];
    [prompt addButtonWithTitle:@"Cancel"];
    if (canQuit)
      proceed.keyEquivalent = @"";
    if ([prompt runModal] != NSAlertFirstButtonReturn)
      return NO;
    if (!canQuit)
      continue;
    quitRequested = YES;
    if ([current terminate]) {
      NSDate *deadline = [NSDate dateWithTimeIntervalSinceNow:5];
      while (!current.terminated && deadline.timeIntervalSinceNow > 0) {
        [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.05]];
      }
    }
  }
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
    if (!valid(payload)) {
      notice(@"Installer verification failed", @"Download a fresh copy of the RibbonBar installer.");
      return 1;
    }
    NSString *version = versionOf(payload);
    NSString *oldVersion = versionOf(app);
    NSString *action = update ? @"Update" : @"Install";
    if ([oldVersion isEqual:version])
      action = @"Reinstall";
    else if (oldVersion.length && [oldVersion compare:version options:NSNumericSearch] == NSOrderedDescending)
      action = @"Downgrade";
    NSAlert *a = [NSAlert new];
    a.messageText = [NSString stringWithFormat:@"%@ RibbonBar %@", action, version];
    NSString *location =
        update && oldVersion.length
            ? [NSString stringWithFormat:
                            @"Replaces version %@ in your Applications folder and keeps compatible settings.",
                            oldVersion]
            : @"Installs in your Applications folder.";
    a.informativeText =
        [location stringByAppendingString:@" Requires a MacBook Pro with a Touch Bar. On-device AI requires "
                                          @"Apple silicon, macOS 26 or newer and Apple Intelligence."];
    NSButton *option = [NSButton checkboxWithTitle:login ? @"Login startup already configured"
                                                         : @"Start at login and recover after a crash"
                                            target:nil
                                            action:nil];
    option.state = login ? NSControlStateValueOn : NSControlStateValueOff;
    option.enabled = !login;
    [option sizeToFit];
    a.accessoryView = option;
    [a addButtonWithTitle:action];
    [a addButtonWithTitle:@"Cancel"];
    if ([a runModal] != NSAlertFirstButtonReturn)
      return 0;
    if (!prepareUpdate(app, action))
      return 0;
    NSError *error = nil;
    if (!deploy(payload, home, option.state == NSControlStateValueOn, &error)) {
      notice(@"Installation stopped", error.localizedDescription);
      return 1;
    }
    NSAlert *done = [NSAlert new];
    done.messageText = [NSString stringWithFormat:@"RibbonBar %@ is ready", version];
    done.informativeText =
        @"Click the divided rectangle in the menu bar. Choose Permissions… for app access, Customize "
        @"RibbonBar for your layout, or Automations → AI toolbar for AI tools.";
    if (!login && option.state == NSControlStateValueOn)
      done.informativeText =
          [done.informativeText stringByAppendingString:@" Automatic startup begins at your next sign-in."];
    [done addButtonWithTitle:@"Open RibbonBar"];
    [done addButtonWithTitle:@"Done"];
    if ([done runModal] == NSAlertFirstButtonReturn &&
        ![NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:app]])
      notice(@"Open RibbonBar manually", app);
    return 0;
  }
}
#endif
