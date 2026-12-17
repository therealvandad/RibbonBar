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
@end
