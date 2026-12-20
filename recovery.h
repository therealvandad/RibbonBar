// Observe only process liveness. No screen captures, root privileges or repeated service resets.
#import <sys/sysctl.h>
static void barProcesses(pid_t *server, pid_t *strip) {
  *server = *strip = 0;
  int mib[] = {CTL_KERN, KERN_PROC, KERN_PROC_ALL, 0};
  size_t n = 0;
  if (sysctl(mib, 4, NULL, &n, NULL, 0) || !n)
    return;
  n += 4096;
  struct kinfo_proc *list = malloc(n);
  if (!list)
    return;
  if (!sysctl(mib, 4, list, &n, NULL, 0))
    for (size_t i = 0; i < n / sizeof(*list); i++) {
      struct extern_proc proc = list[i].kp_proc;
      if (!strcmp(proc.p_comm, "TouchBarServer"))
        *server = proc.p_pid;
      if (!strcmp(proc.p_comm, "ControlStrip") && list[i].kp_eproc.e_ucred.cr_uid == getuid())
        *strip = proc.p_pid;
    }
  free(list);
}
@interface Ribbon ()
@property pid_t serverPID, stripPID;
@property NSInteger missed;
@property double lastRepair;
@property BOOL resting;
@property NSMenuItem *health;
@property BOOL repairPaused, observedAttachment, repairPending;
@property NSInteger failedRepairs;
@property NSString *trackedLayout;
@end

// A layout version changes on an atomic write, including a migration. No user text in the marker.
static NSString *rbLayoutVersion(NSString *file) {
  NSDictionary *attrs = [NSFileManager.defaultManager attributesOfItemAtPath:file error:nil];
  if (!attrs)
    return nil;
  return [NSString stringWithFormat:@"%@/%@/%.6f", attrs[NSFileSystemFileNumber], attrs[NSFileSize],
                                    [attrs.fileModificationDate timeIntervalSince1970]];
}
static NSDictionary *rbMinimalLayout(NSDictionary *base) {
  NSMutableDictionary *minimal = [base mutableCopy], *pages = [base[@"pages"] mutableCopy],
                      *smart = [base[@"smart"] mutableCopy];
  pages[@"Home"] = @[ @"m1", @"clock" ];
  for (NSString *name in @[ @"adaptive", @"canvas", @"wordBar", @"suggest", @"autoContext", @"copySignal" ])
    smart[name] = @NO;
  minimal[@"pages"] = pages;
  minimal[@"smart"] = smart;
  minimal[@"startup"] = @"Home";
  minimal[@"auto"] = @NO;
  minimal[@"reduce"] = @YES;
  minimal[@"floating"] = @YES;
  return minimal;
}
static NSString *rbMachineKey(void) {
  char model[128] = {0};
  size_t n = sizeof(model);
  if (sysctlbyname("hw.model", model, &n, NULL, 0) != 0)
    strlcpy(model, "Unknown", sizeof(model));
  return
      [NSString stringWithFormat:@"%s / %@", model, NSProcessInfo.processInfo.operatingSystemVersionString];
}
static BOOL rbModalAvailable(void) {
  return presence && closeBox &&
         [NSTouchBar
             respondsToSelector:@selector(presentSystemModalTouchBar:placement:systemTrayItemIdentifier:)] &&
         [NSTouchBar respondsToSelector:@selector(dismissSystemModalTouchBar:)] &&
         [NSTouchBarItem respondsToSelector:@selector(addSystemTrayItem:)] &&
         [NSTouchBarItem respondsToSelector:@selector(removeSystemTrayItem:)];
}
static NSString *rbRepairProblem(pid_t server, pid_t strip, BOOL didAttach, BOOL visible) {
  if (!server)
    return @"Touch Bar service unavailable";
  if (!strip)
    return @"Control Strip service unavailable";
  if (didAttach && !visible)
    return @"RibbonBar could not attach";
  return nil;
}
static const NSInteger rbRepairLimit = 3;
