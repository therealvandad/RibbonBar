#define INSTALL_TEST
#import "Installer.m"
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
    assert(deploy(src, tmp, YES, &err));
    assert([[NSString stringWithContentsOfFile:settings encoding:4 error:nil] isEqual:@"unchanged"]);
    assert([[NSDictionary dictionaryWithContentsOfFile:plist][@"ProgramArguments"][0]
        isEqual:join(dest, @"Contents/MacOS/RibbonBar")]);
    assert(!deploy(tmp, tmp, YES, &err) && valid(dest));
    assert([files removeItemAtPath:tmp error:nil]);
    NSLog(@"Clean install, upgrade, login option, settings preservation and invalid payload tests passed");
  }
}
