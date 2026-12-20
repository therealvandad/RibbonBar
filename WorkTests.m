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
      @"openTool('Editor',config.smart);commit('Type','teh');let el=$('draft');el.setSelectionRange(3,3);"
       "refreshWords(el);showWords(wordToken,{replace:'teh',words:['the'],type:'Correction'});"
       "footer.firstChild.click();if(el.value!=='the ')throw Error('tap correction');"
       "restore(cursor-1);if(el.value!=='teh')throw Error('undo correction');"
       "refreshWords(el);showWords(wordToken,{replace:'teh',words:['the'],type:'Correction'});"
       "el.setSelectionRange(1,1);footer.firstChild.click();if(el.value!=='teh')throw Error('stale caret');"
       "commit('Type','teh world');el.setSelectionRange(3,3);refreshWords(el);"
       "showWords(wordToken,{replace:'teh',words:['the'],type:'Correction'});"
       "footer.firstChild.click();if(el.value!=='the world')throw Error('duplicate space');"
       "commit('Type','hello world');"
       "if($('draft').value!=='hello world')throw Error('editor');"
       "$('find').value='world';matches();"
       "openTool('Canvas',config.smart);layerBar();if(!document.querySelector('canvas'))throw "
       "Error('canvas');"
       "openTool('Video',config.smart);if(timeLabel(125)!=='02:05')throw Error('clock');"
       "openTool('Slides',config.smart);sessionStart=Date.now()-62000;if(elapsed()!=='01:02')throw "
       "Error('elapsed');"
       "reviewSelection(config.smart,{text:'Draft',task:'Summarize'});"
       "if(pending||$('prompt').value!=='Draft'||!$('instruction').value)throw Error('review');"
       "chooseTask('Translate');$('language').value='Persian';$('language').dispatchEvent(new "
       "Event('input'));"
       "if(!composePrompt().includes('Persian')||pending)throw Error('language');"
       "$('switchAI').click();if(!classic||composePrompt('Test')!=='Test\\nDraft')throw Error('classic');"
       "$('switchAI').click();if(classic||pending)throw Error('toggle');"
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
