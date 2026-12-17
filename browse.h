// Network content never shares a configuration, message handler or data store with Studio.
- (void)browse {
  if (!R[@"browser"]) {
    NSWindow *win = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 940, 640)
                                                styleMask:15
                                                  backing:2
                                                    defer:NO];
    win.releasedWhenClosed = NO;
    [win center];
    win.title = @"RibbonBar Browser";
    R[@"browser"] = win;
    R[@"tabs"] = [NSMutableArray array];
    R[@"closed"] = [NSMutableArray array];
    R[@"store"] = [WKWebsiteDataStore nonPersistentDataStore];
    NSTextField *field = [[NSTextField alloc] initWithFrame:NSMakeRect(12, 604, 915, 26)];
    field.placeholderString = @"Enter an HTTPS address";
    field.autoresizingMask = NSViewWidthSizable | NSViewMinYMargin;
    field.target = self;
    field.action = @selector(navigate:);
    [win.contentView addSubview:field];
    R[@"url"] = field;
  }
  if (![R[@"tabs"] count])
    [self addTab:nil private:NO];
  NSWindow *w = R[@"browser"];
  [w makeKeyAndOrderFront:nil];
  [NSApp activateIgnoringOtherApps:YES];
  [w makeFirstResponder:R[@"url"]];
  [self tabStrip];
}
- (void)navigate:(NSTextField *)f {
  NSString *v =
      [f.stringValue stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
  NSURL *url = [NSURL URLWithString:[v containsString:@"://"] ? v : [@"https://" stringByAppendingString:v]];
  if ([url.scheme.lowercaseString isEqual:@"https"] && url.host.length)
    [(WKWebView *)R[@"current"] loadRequest:[NSURLRequest requestWithURL:url]];
  else
    [self flash:@"Use HTTPS"];
}
- (void)addTab:(NSURL *)url private:(BOOL)priv {
  WKWebViewConfiguration *cfg = [WKWebViewConfiguration new];
  cfg.websiteDataStore = priv ? [WKWebsiteDataStore nonPersistentDataStore] : R[@"store"];
  NSWindow *w = R[@"browser"];
  NSRect frame = w.contentView.bounds;
  frame.size.height -= 44;
  [cfg.userContentController
      addUserScript:[[WKUserScript alloc]
                          initWithSource:@"document.addEventListener('click',e=>{let "
                                         @"a=e.target.closest?.('a');if(a&&a.hash&&a.pathname===location."
                                         @"pathname)window.ribbonReturn=scrollY},true)"
                           injectionTime:WKUserScriptInjectionTimeAtDocumentStart
                        forMainFrameOnly:YES
                          inContentWorld:WKContentWorld.defaultClientWorld]];
  WKWebView *tab = [[WKWebView alloc] initWithFrame:frame configuration:cfg];
  tab.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
  tab.identifier = priv ? @"Private" : @"Tab";
  tab.navigationDelegate = (id)self;
  [R[@"tabs"] addObject:tab];
  [self selectTab:tab];
  if (url)
    [tab loadRequest:[NSURLRequest requestWithURL:url]];
  else
    [w makeFirstResponder:R[@"url"]];
}
- (void)selectTab:(WKWebView *)tab {
  [R[@"current"] removeFromSuperview];
  R[@"current"] = tab;
  NSWindow *w = R[@"browser"];
  NSRect f = w.contentView.bounds;
  f.size.height -= 44;
  tab.frame = f;
  [w.contentView addSubview:tab];
  [R[@"url"] setStringValue:tab.URL.absoluteString ?: @""];
  w.title = [NSString stringWithFormat:@"%@   ·   %@", tab.identifier, tab.title ?: @"RibbonBar Browser"];
}
- (void)webView:(WKWebView *)v
    decidePolicyForNavigationAction:(WKNavigationAction *)action
                    decisionHandler:(void (^)(WKNavigationActionPolicy))handler {
  NSURL *url = action.request.URL;
  handler([url.scheme.lowercaseString isEqual:@"https"] || [url.absoluteString isEqual:@"about:blank"]
              ? WKNavigationActionPolicyAllow
              : WKNavigationActionPolicyCancel);
}
- (void)webView:(WKWebView *)v didFinishNavigation:(WKNavigation *)nav {
  if (v == R[@"current"]) {
    [R[@"url"] setStringValue:v.URL.absoluteString ?: @""];
    [R[@"browser"] setTitle:[NSString stringWithFormat:@"%@   ·   %@", v.identifier, v.title ?: @""]];
  }
  [v callAsyncJavaScript:@"const link=document.querySelector('link[rel~=icon]');if(!link||new "
                         @"URL(link.href).origin!==location.origin)return '';let i=new "
                         @"Image;i.src=link.href;await i.decode();let "
                         @"c=document.createElement('canvas');c.width=c.height=32;c.getContext('2d')."
                         @"drawImage(i,0,0,32,32);return c.toDataURL()"
      arguments:@{}
      inFrame:nil
      inContentWorld:WKContentWorld.defaultClientWorld
      completionHandler:^(id r, NSError *err) {
        if ([r isKindOfClass:NSString.class] && [r length] < 20000)
          v.toolTip = r;
      }];
}
- (void)tabStrip {
  NSArray *tabs = [R[@"tabs"] copy];
  WKWebView *active = R[@"current"];
  RBWeak;
  [self strip:@"Browse"
        items:@[
          @"＋ Tab", @"Private",
          @{@"t" : shortLabel(active.URL.host ?: @"Slide tabs", 28),
            @"w" : @2.8,
            @"drag" : @YES},
          @"Closed", @"Audio", @"Page", @"Close"
        ]
      handler:^(NSInteger i, double x, NSInteger phase) {
        RBStrong;
        if (i < 2)
          [s addTab:nil private:i == 1];
        if (i == 2) {
          WKWebView *candidate = tabs[rbIndex(x, tabs.count)];
          RBPad *pad = s.row.subviews[3];
          pad.caption = shortLabel(candidate.URL.host ?: candidate.identifier, 25);
          NSImage *icon = inlineImage(candidate.toolTip);
          if (icon)
            pad.picture = [NSImage imageWithSize:pad.bounds.size
                                         flipped:NO
                                  drawingHandler:^BOOL(NSRect f) {
                                    [icon drawInRect:NSMakeRect(8, 4, 20, 20)];
                                    return YES;
                                  }];
          else
            pad.picture = nil;
          if (phase == 2)
            [s selectTab:candidate];
          if (phase < 2)
            return;
        }
        if (i == 3) {
          [s reopenTabs];
          return;
        }
        if (i == 4) {
          [s audioTabs];
          return;
        }
        if (i == 5) {
          [s browserPage];
          return;
        }
        if (i == 6) {
          NSMutableArray *closed = s.runtime[@"closed"], *live = s.runtime[@"tabs"];
          if (active.URL.host && ![active.identifier isEqual:@"Private"]) {
            [closed insertObject:active.URL atIndex:0];
            if (closed.count > 3)
              [closed removeLastObject];
          }
          [active stopLoading];
          [live removeObject:active];
          if (!live.count)
            [s addTab:nil private:NO];
          else
            [s selectTab:live.lastObject];
        }
        [s tabStrip];
      }];
}
- (void)reopenTabs {
  NSArray *closed = [R[@"closed"] copy];
  NSMutableArray *names = [NSMutableArray arrayWithObject:@"Tabs"];
  for (NSURL *url in closed)
    [names addObject:url.host];
  RBWeak;
  [self strip:@"Browse"
        items:names
      handler:^(NSInteger i, double x, NSInteger p) {
        RBStrong;
        if (i) {
          [s.runtime[@"closed"] removeObjectAtIndex:i - 1];
          [s addTab:closed[i - 1] private:NO];
        }
        [s tabStrip];
      }];
}
- (void)audioTabs {
  NSArray *tabs = [R[@"tabs"] copy];
  NSMutableArray *playing = [NSMutableArray array], *names = [NSMutableArray arrayWithObject:@"Tabs"];
  __block NSInteger left = tabs.count;
  RBWeak;
  for (WKWebView *v in tabs)
    [v evaluateJavaScript:
            @"Array.from(document.querySelectorAll('audio,video')).some(e=>!e.paused&&!e.muted&&e.volume>0)"
        completionHandler:^(id r, NSError *e) {
          if ([r boolValue]) {
            [playing addObject:v];
            [names addObject:v.URL.host ?: @"Media"];
          }
          if (--left || ![R[@"surface"] isEqual:@"Browse"])
            return;
          if (!playing.count)
            [names addObject:@"No audible media"];
          [self strip:@"Browse"
                items:names
              handler:^(NSInteger i, double x, NSInteger p) {
                RBStrong;
                if (i && i <= playing.count)
                  [playing[i - 1]
                      evaluateJavaScript:@"document.querySelectorAll('audio,video').forEach(e=>e.muted=true)"
                       completionHandler:nil];
                [s tabStrip];
              }];
        }];
}
- (void)browserPage {
  WKWebView *v = R[@"current"];
  RBWeak;
  [self strip:@"Reading"
        items:@[
          @"Tabs", @"Back", @"Forward", @"Reload", @"−", @"＋", @"100%", @"Sound on", @"Headings", @"Return"
        ]
      handler:^(NSInteger i, double x, NSInteger p) {
        RBStrong;
        if (i == 0)
          [s tabStrip];
        if (i == 1)
          [v goBack];
        if (i == 2)
          [v goForward];
        if (i == 3)
          [v reload];
        if (i == 4 || i == 5)
          v.pageZoom = MAX(.5, MIN(3, v.pageZoom + (i == 4 ? -.1 : .1)));
        if (i == 6)
          v.pageZoom = 1;
        if (i == 7)
          [v evaluateJavaScript:@"document.querySelectorAll('audio,video').forEach(e=>e.muted=false)"
              completionHandler:nil];
        if (i == 8)
          [s headings:v];
        if (i == 9)
          [v callAsyncJavaScript:@"if(window.ribbonReturn!=null)scrollTo(0,window.ribbonReturn)"
                       arguments:@{}
                         inFrame:nil
                  inContentWorld:WKContentWorld.defaultClientWorld
               completionHandler:nil];
      }];
}
- (void)headings:(WKWebView *)v {
  [v evaluateJavaScript:
          @"(()=>{const h=[...document.querySelectorAll('h1,h2,h3')];return "
          @"[h.map(n=>n.textContent.slice(0,32)),h.filter(n=>n.getBoundingClientRect().top<=12).length-1]})()"
      completionHandler:^(id data, NSError *error) {
        if (![data isKindOfClass:NSArray.class] || ![R[@"surface"] isEqual:@"Reading"])
          return;
        NSArray *list = data[0];
        if (!list.count) {
          [self flash:@"No headings"];
          return;
        }
        RBWeak;
        [self strip:@"Reading"
              items:@[
                @"Tabs", @{
                  @"t" : @"Slide through headings",
                  @"x" : @(MAX(0, [data[1] intValue]) / (double)MAX(1, (int)list.count - 1)),
                  @"drag" : @YES,
                  @"w" : @5
                },
                @"Return"
              ]
            handler:^(NSInteger i, double x, NSInteger p) {
              RBStrong;
              if (!i)
                [s tabStrip];
              if (i == 1) {
                NSInteger n = rbIndex(x, list.count);
                [s.row.subviews[2] setCaption:list[n]];
                if (p == 2)
                  [v callAsyncJavaScript:@"window.ribbonReturn=scrollY;document.querySelectorAll('h1,h2,h3')["
                                         @"n]?.scrollIntoView()"
                               arguments:@{
                                 @"n" : @(n)
                               }
                                 inFrame:nil
                          inContentWorld:WKContentWorld.defaultClientWorld
                       completionHandler:nil];
              }
              if (i == 2)
                [v callAsyncJavaScript:@"if(window.ribbonReturn!=null)scrollTo(0,window.ribbonReturn)"
                             arguments:@{}
                               inFrame:nil
                        inContentWorld:WKContentWorld.defaultClientWorld
                     completionHandler:nil];
            }];
      }];
}
