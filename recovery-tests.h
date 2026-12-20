{
  // Exercise the state transitions in isolation. Never replace the current user's layout.
  NSDictionary *last = @{@"layout" : @"layout-a", @"attempts" : @2};
  assert(rbStartupFailures(last, @"layout-a") == 2);
  assert(rbStartupFailures(last, @"layout-b") == 0);
  assert(rbStartupFailures(nil, @"layout-a") == 0);
  NSString *testPath = [NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString];
  assert(rbLayoutVersion(testPath) == nil);
  assert([@"a" writeToFile:testPath atomically:YES encoding:NSUTF8StringEncoding error:nil]);
  NSString *version = rbLayoutVersion(testPath);
  assert(version.length && [version isEqual:rbLayoutVersion(testPath)]);
  assert([@"next layout" writeToFile:testPath atomically:YES encoding:NSUTF8StringEncoding error:nil]);
  assert(![version isEqual:rbLayoutVersion(testPath)]);
  [NSFileManager.defaultManager removeItemAtPath:testPath error:nil];

  NSDictionary *safe = rbMinimalLayout(config);
  assert([safe[@"pages"][@"Home"] count] == 2 && [safe[@"startup"] isEqual:@"Home"]);
  assert(![safe[@"smart"][@"adaptive"] boolValue] && ![safe[@"smart"][@"canvas"] boolValue]);
  assert(safe[@"pages"] != config[@"pages"] && safe[@"smart"] != config[@"smart"]);
  assert(!rbRepairProblem(1, 2, YES, YES));
  assert(!rbRepairProblem(1, 2, NO, NO)); // unverified AppKit visibility is inconclusive
  assert(rbRepairProblem(1, 2, YES, NO) && rbRepairProblem(0, 2, YES, YES) &&
         rbRepairProblem(1, 0, YES, YES));
  assert(rbRepairLimit == 3);
  assert(rbMachineKey().length > 0);
  Ribbon *probe = [Ribbon new];
  probe.runtime = [@{@"noLocalModel" : @YES} mutableCopy];
  probe.cfg = config;
  assert(![probe canUseControl:@"tool.AI"] && [probe canUseControl:@"clock"]);
  probe.runtime[@"noLocalModel"] = @NO;
  assert([probe canUseControl:@"tool.AI"]);
  NSLog(@"Recovery layout, reconnect diagnosis and platform checks passed");
}
