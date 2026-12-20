#define INSTALL_TEST
#import "Installer.m"

// Simulate a disk failure just after the previous copy moves out of the way.
@interface FailingSwap : NSFileManager
@property BOOL rejectedStage;
@end
@implementation FailingSwap
- (BOOL)moveItemAtPath:(NSString *)src toPath:(NSString *)dest error:(NSError **)error {
  if ([src.lastPathComponent hasPrefix:@".RibbonBar-"] &&
      ![src.lastPathComponent hasPrefix:@".RibbonBar-backup-"] &&
      [dest.lastPathComponent isEqual:@"RibbonBar.app"]) {
    self.rejectedStage = YES;
    return reject(error, @"Simulated replacement failure");
  }
  return [super moveItemAtPath:src toPath:dest error:error];
}
@end

int main() {
  @autoreleasepool {
    files = NSFileManager.defaultManager;
    NSString *tmp = join(NSTemporaryDirectory(), NSUUID.UUID.UUIDString),
             *src = join(files.currentDirectoryPath, @"build/RibbonBar.app");
    NSError *err = nil;
    assert(deploy(src, tmp, NO, &err));
    NSString *dest = join(tmp, @"Applications/RibbonBar.app"),
             *plist = join(tmp, @"Library/LaunchAgents/local.ribbonbar.RibbonBar.plist");
    assert(valid(dest) && ![files fileExistsAtPath:plist]);
    NSString *settings = join(tmp, @"Library/Application Support/RibbonBar/settings.json");
    assert([files createDirectoryAtPath:settings.stringByDeletingLastPathComponent
            withIntermediateDirectories:YES
                             attributes:nil
                                  error:&err]);
    assert([@"unchanged" writeToFile:settings atomically:YES encoding:4 error:&err]);
    assert([versionOf(dest) isEqual:versionOf(src)]);
    NSString *lock = join(settings.stringByDeletingLastPathComponent, @"instance.lock");
    int held = open(lock.fileSystemRepresentation, O_RDWR);
    assert(held >= 0 && flock(held, LOCK_EX | LOCK_NB) == 0);
    assert(!deploy(src, tmp, YES, &err));
    assert([err.localizedDescription containsString:@"still running"] && ![files fileExistsAtPath:plist]);
    close(held);

    NSNumber *original = [files attributesOfItemAtPath:dest error:nil][NSFileSystemFileNumber];
    FailingSwap *failure = [FailingSwap new];
    files = failure;
    assert(!deploy(src, tmp, YES, &err) && failure.rejectedStage);
    files = NSFileManager.defaultManager;
    assert([original isEqual:[files attributesOfItemAtPath:dest error:nil][NSFileSystemFileNumber]]);
    assert([files contentsOfDirectoryAtPath:dest.stringByDeletingLastPathComponent error:nil].count == 1);
    assert(valid(dest) && ![files fileExistsAtPath:plist]);

    NSString *broken = join(tmp, @"Damaged.app");
    assert([files copyItemAtPath:src toPath:broken error:&err]);
    assert([@"damaged" writeToFile:join(broken, @"Contents/Resources/work.js")
                        atomically:YES
                          encoding:NSUTF8StringEncoding
                             error:&err]);
    assert(!deploy(broken, tmp, YES, &err));
    assert([original isEqual:[files attributesOfItemAtPath:dest error:nil][NSFileSystemFileNumber]]);
    assert(![files fileExistsAtPath:plist]);

    assert(deploy(src, tmp, YES, &err));
    assert([[NSString stringWithContentsOfFile:settings encoding:4 error:nil] isEqual:@"unchanged"]);
    assert([[NSDictionary dictionaryWithContentsOfFile:plist][@"ProgramArguments"][0]
        isEqual:join(dest, @"Contents/MacOS/RibbonBar")]);
    assert(!deploy(tmp, tmp, YES, &err) && valid(dest));
    assert([files removeItemAtPath:tmp error:nil]);
    NSLog(@"Installer tests passed for clean install, upgrade, login, settings, lock contention, rollback "
          @"and payload integrity");
  }
}
