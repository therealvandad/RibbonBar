// Migrate user layouts while filtering retired tools and their references.
static NSDictionary *coreSettings(NSDictionary *base, NSDictionary *saved) {
  if (![saved isKindOfClass:NSDictionary.class] || ![saved[@"actions"] isKindOfClass:NSDictionary.class] ||
      ![saved[@"pages"] isKindOfClass:NSDictionary.class] ||
      ![saved[@"pages"][@"Home"] isKindOfClass:NSArray.class] ||
      [saved[@"looks"] count] <= [saved[@"look"] unsignedIntegerValue] ||
      [saved[@"themes"] count] <= [saved[@"theme"] unsignedIntegerValue] || [saved[@"limit"] intValue] < 1)
    return base;
  NSMutableDictionary *cfg = [base mutableCopy], *keys = [base[@"actions"] mutableCopy],
                      *pages = [base[@"pages"] mutableCopy];
  for (NSString *key in base)
    if (saved[key] && ![key isEqual:@"looks"])
      cfg[key] = saved[key];
  NSMutableDictionary *settings = [base[@"smart"] mutableCopy];
  if ([saved[@"smart"] isKindOfClass:NSDictionary.class])
    [settings addEntriesFromDictionary:saved[@"smart"]];
  NSMutableDictionary *prompts = [base[@"smart"][@"prompts"] mutableCopy];
  if ([settings[@"prompts"] isKindOfClass:NSDictionary.class])
    [prompts addEntriesFromDictionary:settings[@"prompts"]];
  if (prompts)
    settings[@"prompts"] = prompts;
  cfg[@"smart"] = settings;
  NSSet *retired = [NSSet setWithArray:@[
    @"File tools", @"Playback", @"Output", @"Start", @"Schedule", @"Clocks", @"Displays", @"Restore",
    @"Countdowns", @"Rhythm", @"Privacy", @"Markers", @"Devices", @"Favorites", @"Test strip", @"Create",
    @"Selection", @"Drawer"
  ]];
  for (NSString *key in saved[@"actions"]) {
    NSMutableDictionary *action = [saved[@"actions"][key] mutableCopy];
    if ([@[ @"safe", @"hide", @"blank" ] containsObject:key] ||
        [@[ @"plus", @"range", @"blank" ] containsObject:action[@"kind"]] ||
        ([action[@"kind"] isEqual:@"page"] && [retired containsObject:action[@"value"]]))
      continue;
    [action removeObjectForKey:@"hold"];
    keys[key] = action;
  }
  for (NSString *page in saved[@"pages"]) {
    if ([retired containsObject:page])
      continue;
    NSMutableArray *row = [NSMutableArray array];
    for (NSString *uid in saved[@"pages"][page])
      if (keys[uid])
        [row addObject:uid];
    if (row.count || !pages[page])
      pages[page] = row;
  }
  NSMutableDictionary *profiles = [cfg[@"profiles"] mutableCopy];
  for (NSString *app in profiles.allKeys)
    if (!pages[profiles[app]])
      [profiles removeObjectForKey:app];
  cfg[@"profiles"] = profiles;
  cfg[@"actions"] = keys;
  cfg[@"pages"] = pages;
  if (!pages[cfg[@"startup"]])
    cfg[@"startup"] = @"Home";
  if ([cfg[@"look"] unsignedIntegerValue] >= [base[@"looks"] count])
    cfg[@"look"] = base[@"look"];
  return cfg;
}
