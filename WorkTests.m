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
  if ([message.body isEqual:@"screenInfo"])
    return;
  if (![message.body isEqual:@"ready"])
    return;
  NSDictionary *cfg = [self read:@"default.json"];
  NSDictionary *args = @{@"config" : cfg, @"defaults" : cfg, @"packs" : [self read:@"optional.json"]};
  NSString *script =
      @"openTool('Editor',config.smart);commit('Type','hello world');"
       "if($('draft').value!=='hello world')throw Error('editor');"
       "$('find').value='world';matches();"
       "openTool('Canvas',config.smart);layerBar();if(!document.querySelector('canvas'))throw "
       "Error('canvas');"
       "openTool('Video',config.smart);openTool('Slides',config.smart);openTool('AI',config.smart);"
       "receive('local reply');if($('answer').textContent!=='local reply')throw Error('ai');"
       "openTool('Editor',config.smart);return $('draft').value;";
  [self.view callAsyncJavaScript:script
                       arguments:args
                         inFrame:nil
                  inContentWorld:WKContentWorld.pageWorld
               completionHandler:^(id result, NSError *error) {
                 NSLog(@"Workspace smoke test %@ %@", result, error ?: @"");
                 if (![result isEqual:@"hello world"])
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
    [config.userContentController addScriptMessageHandler:runner name:@"work"];
    runner.resources = [NSFileManager.defaultManager.currentDirectoryPath
        stringByAppendingPathComponent:@"build/RibbonBar.app/Contents/Resources"];
    runner.view = [[WKWebView alloc] initWithFrame:NSMakeRect(0, 0, 1050, 680) configuration:config];
    NSURL *url = [NSURL fileURLWithPath:runner.resources];
    [runner.view loadFileURL:[url URLByAppendingPathComponent:@"work.html"] allowingReadAccessToURL:url];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 15 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
      NSLog(@"Studio did not load");
      exit(3);
    });
    [NSApp run];
  }
}
