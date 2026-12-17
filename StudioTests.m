#import <Cocoa/Cocoa.h>
#import <WebKit/WebKit.h>
@interface Runner : NSObject <WKScriptMessageHandler>
@property WKWebView *view;
@property NSString *resources;
@end
@implementation Runner
- (id)read:(NSString *)name {
  NSData *data = [NSData dataWithContentsOfFile:[self.resources stringByAppendingPathComponent:name]];
  return [NSJSONSerialization JSONObjectWithData:data options:0 error:nil];
}
- (void)userContentController:(WKUserContentController *)controller
      didReceiveScriptMessage:(WKScriptMessage *)message {
  if (![message.body isEqual:@"load"])
    exit(2);
  NSDictionary *cfg = [self read:@"default.json"];
  NSDictionary *args = @{
    @"config" : cfg,
    @"defaults" : cfg,
    @"ideas" : [self read:@"catalog.json"],
    @"packs" : [self read:@"optional.json"]
  };
  NSString *script =
      @"init(config,defaults,ideas,packs);$('done').click();$('ideas').click();"
       "const count=$('items').children.length; "
       "$('items').querySelector('button').click();$('filter').value='Saved';items();"
       "const saved=$('items').children.length;$('packs').click();const "
       "profileCount=$('items').children.length;$('items').querySelector('button').click();"
       "$('custom').click(); appPicked('Sample','/Applications/Sample.app');"
       "return "
       "[count,saved,profileCount,Object.keys(c.pages).length,$('value').value,$('cards').children.length];";
  [self.view callAsyncJavaScript:script
                       arguments:args
                         inFrame:nil
                  inContentWorld:WKContentWorld.pageWorld
               completionHandler:^(id result, NSError *error) {
                 NSLog(@"Studio smoke test %@ %@", result, error ?: @"");
                 if (![result isEqual:@[ @100, @1, @9, @40, @"/Applications/Sample.app", @78 ]])
                   exit(1);
                 exit(0);
               }];
}
@end
int main() {
  @autoreleasepool {
    [NSApplication sharedApplication];
    Runner *runner = [Runner new];
    WKWebViewConfiguration *config = [WKWebViewConfiguration new];
    [config.userContentController addScriptMessageHandler:runner name:@"studio"];
    runner.resources = [NSFileManager.defaultManager.currentDirectoryPath
        stringByAppendingPathComponent:@"build/RibbonBar.app/Contents/Resources"];
    runner.view = [[WKWebView alloc] initWithFrame:NSMakeRect(0, 0, 1050, 680) configuration:config];
    NSURL *url = [NSURL fileURLWithPath:runner.resources];
    [runner.view loadFileURL:[url URLByAppendingPathComponent:@"studio.html"] allowingReadAccessToURL:url];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 15 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
      NSLog(@"Studio did not load");
      exit(3);
    });
    [NSApp run];
  }
}
