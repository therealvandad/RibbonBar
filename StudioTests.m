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
  if (![message.body isEqual:@"load"])
    exit(2);
  NSDictionary *cfg = [self read:@"default.json"];
  NSDictionary *args = @{@"config" : cfg, @"defaults" : cfg, @"packs" : [self read:@"optional.json"]};
  NSString *script =
      @"init(config,defaults,packs);$('switchPage').click();$('findPage').value='Capture';pageMatches();"
       "$('results').firstChild.click();if(p!=='Capture'||$('jump').open)throw Error('search');"
       "selectPage('Write',3);if(index!==3||p!=='Write')throw Error('edit');"
       "$('style').click();const btn=[...document.querySelectorAll('#inspector "
       "button')].find(x=>x.textContent==='Dusk');"
       "btn.click();if(c.smart.canvasAccent!=='C6AAFF')throw Error('palette');"
       "$('behavior').click();if(!document.querySelector('#inspector input'))throw Error('preferences');"
       "if(pathCost('m1')!==1)throw Error('route');"
       "copyKey(c.pages.Write,c.pages.Write[3],3);if(c.actions[c.pages.Write[4]].alias!=='Write.Italic')"
       "throw Error('fork');"
       "if(!document.querySelector('.grip'))throw Error('handles');"
       "showLooks();$('done').click();$('packs').click();const "
       "profileCount=$('items').children.length;$('items').querySelector('button').click();"
       "$('custom').click(); appPicked('Sample','/Applications/Sample.app');"
       "return "
       "[profileCount,Object.keys(c.pages).length,$('value').value,$('cards').children.length];";
  [self.view callAsyncJavaScript:script
                       arguments:args
                         inFrame:nil
                  inContentWorld:WKContentWorld.pageWorld
               completionHandler:^(id result, NSError *error) {
                 NSLog(@"Studio smoke test %@ %@", result, error ?: @"");
                 if (![result isEqual:@[ @9, @40, @"/Applications/Sample.app", @78 ]])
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
