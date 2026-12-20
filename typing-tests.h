// Isolated fake caret values and identifiers. No real text replacement or shortcut is attempted.
{
  NSArray *dicts = @[ @"en_US", @"de_DE", @"fa_IR" ];
  assert([rbDictionary(@"de", dicts, @"en_US") isEqual:@"de_DE"]);
  assert([rbDictionary(@"fa-IR", dicts, @"en_US") isEqual:@"fa_IR"]);
  assert([rbDictionary(@"xx", dicts, @"en_US") isEqual:@"en_US"]);
  assert(!rbReadyToRank(14.20, 13, 14, .45));
  assert(!rbReadyToRank(14.42, 14, 12, .45));
  assert(rbReadyToRank(14.50, 13, 14, .45));
  NSArray *generic = @[ @"Ask AI", @"Capture", @"Checklist" ];
  assert(rbWeakPair(generic, @"app", NO, nil));
  assert(!rbWeakPair(generic, @"app", NO, @{@"Checklist" : @2}));
  assert(!rbWeakPair(generic, @"selection", NO, nil));
  NSArray *code = rbCandidates(@"com.microsoft.VSCode", @"typing", YES, NO, opts);
  assert(([code[0] isEqual:@"Find"] && [code[1] isEqual:@"Next tab"] && ![code containsObject:@"Words"]));
  assert(rbCode(@"com.apple.Terminal") && rbCode(@"com.jetbrains.intellij") &&
         !rbCode(@"com.apple.TextEdit"));
  assert(rbNoProse(@"com.apple.Terminal", @{}));
  assert(rbNoProse(@"com.apple.dt.Xcode", opts) && !rbNoProse(@"com.apple.dt.Xcode", @{}));
  NSArray *selected = rbCandidates(@"com.apple.Terminal", @"selection", YES, NO, opts);
  assert(([selected[0] isEqual:@"Copy"] && [selected[1] isEqual:@"Find"]));
  NSMutableDictionary *noSelection = [opts mutableCopy];
  noSelection[@"selectionTools"] = @NO;
  assert([rbCandidates(@"test.any.app", @"selection", YES, NO, noSelection)
      isEqual:rbCandidates(@"test.any.app", @"app", YES, NO, noSelection)]);
  NSDictionary *before =
      @{@"field" : @"A",
        @"pid" : @42,
        @"caret" : @5,
        @"length" : @5,
        @"atEnd" : @YES,
        @"prefix" : @"a teh"};
  NSString *newText = rbInsertion(before, rbWords(@"a teh"), @"the", YES);
  assert([newText isEqual:@"the "]);
  NSDictionary *ticket = rbUndoRecord(before, @"teh", newText, 100);
  NSMutableDictionary *after = [@{
    @"field" : @"A",
    @"pid" : @42,
    @"caret" : @6,
    @"length" : @6,
    @"prefix" : @"a the "
  } mutableCopy];
  assert(rbUndoMatches(ticket, after, 101) && !rbUndoMatches(ticket, after, 109));
  NSDictionary *changes =
      @{@"field" : @"B",
        @"pid" : @52,
        @"caret" : @4,
        @"length" : @9,
        @"prefix" : @"b the "};
  for (NSString *part in changes) {
    id original = after[part];
    after[part] = changes[part];
    assert(!rbUndoMatches(ticket, after, 101));
    after[part] = original;
  }
  Ribbon *profile = [Ribbon new];
  profile.cfg = config;
  profile.runtime = [NSMutableDictionary dictionary];
  profile.runtime[@"dismissals"] = [NSMutableDictionary dictionary];
  assert(![profile recordDismissal:@"Focus" bundle:@"test.demo" time:10]);
  assert([profile.runtime[@"dismissals"][@"test.demo"][@"Focus"] doubleValue] == 40);
  assert([profile recordDismissal:@"Focus" bundle:@"test.demo" time:41]);
  assert([profile.runtime[@"dismissals"][@"test.demo"][@"Focus"] doubleValue] > 100000);
  assert(![profile recordDismissal:@"special/Action" bundle:@"test.demo" time:41]);
  assert(![profile recordDismissal:@"Focus" bundle:@"another.demo" time:41]);
  profile.runtime[@"writeFailures"] = [NSMutableDictionary dictionary];
  assert(![profile rejectedEditIn:@"test.demo"]);
  assert([profile rejectedEditIn:@"test.demo"]);
  assert(![profile rejectedEditIn:@"another.demo"]);
  NSLog(@"Keyboard language, rank delay, confidence, code actions, selection, Undo guards and session "
        @"suppression passed");
}
