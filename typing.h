// No key monitoring, clipboard reads or full-field fallback. Keep a single bounded caret sample.
static NSDictionary *rbWords(NSString *prefix) {
  if (!prefix.length || prefix.length > 48)
    return nil;
  static NSRegularExpression *pattern;
  static dispatch_once_t once;
  dispatch_once(&once, ^{
    pattern =
        [NSRegularExpression regularExpressionWithPattern:@"(?:^|[\\s(,،])([\\p{L}\\p{M}‌'’]+)( ?)$"
                                                  options:0
                                                    error:nil];
  });
  NSTextCheckingResult *m = [pattern firstMatchInString:prefix options:0 range:NSMakeRange(0, prefix.length)];
  if (!m)
    return nil;
  NSString *original = [prefix substringWithRange:[m rangeAtIndex:1]];
  if (original.length > 24 || [original containsString:@"\n"])
    return nil;
  NSString *key = original.lowercaseString;
  BOOL space = [m rangeAtIndex:2].length > 0;
  NSDictionary *next = @{
    @"thank" : @[ @"you", @"everyone" ],
    @"how" : @[ @"are", @"much" ],
    @"i" : @[ @"am", @"will" ],
    @"see" : @[ @"you", @"the" ],
    @"looking" : @[ @"forward", @"for" ],
    @"let" : @[ @"me", @"us" ],
    @"good" : @[ @"morning", @"night" ],
    @"could" : @[ @"you", @"we" ],
    @"would" : @[ @"you", @"like" ],
    @"please" : @[ @"let", @"send" ],
    @"سلام" : @[ @"خوبی", @"دوست" ],
    @"خیلی" : @[ @"ممنون", @"خوب" ],
    @"من" : @[ @"هم", @"می‌خواهم" ],
    @"به" : @[ @"شما", @"نظر" ]
  };
  if (space && next[key])
    return @{@"words" : next[key], @"replace" : @"", @"type" : @"Next word"};
  if (original.length < 2)
    return nil;
  NSDictionary *fix = @{
    @"teh" : @"the",
    @"recieve" : @"receive",
    @"wierd" : @"weird",
    @"adress" : @"address",
    @"definately" : @"definitely",
    @"dont" : @"don’t",
    @"im" : @"I’m",
    @"cant" : @"can’t",
    @"thier" : @"their",
    @"becuase" : @"because",
    @"seperate" : @"separate",
    @"میتونم" : @"می‌تونم",
    @"میخواهم" : @"می‌خواهم",
    @"میرم" : @"می‌رم"
  };
  NSMutableOrderedSet *result = [NSMutableOrderedSet orderedSet];
  void (^add)(NSString *) = ^(NSString *word) {
    if (!word.length || word.length > 27 || [word.lowercaseString isEqual:key] ||
        [word rangeOfCharacterFromSet:NSCharacterSet.whitespaceAndNewlineCharacterSet].location != NSNotFound)
      return;
    if ([original.uppercaseString isEqual:original] && ![original.lowercaseString isEqual:original])
      word = word.uppercaseString;
    else if ([original.capitalizedString isEqual:original] && word.length)
      word =
          [[[word substringToIndex:1] uppercaseString] stringByAppendingString:[word substringFromIndex:1]];
    [result addObject:word];
  };
  add(fix[key]);
  NSSpellChecker *sp = NSSpellChecker.sharedSpellChecker;
  NSString *language = sp.language ?: @"en_US";
  if (rbFollowLanguage)
    language = rbDictionary(rbInputLanguage(), sp.availableLanguages, language);
  NSRange range = NSMakeRange(0, original.length);
  BOOL miss = [sp checkSpellingOfString:original
                              startingAt:0
                                language:language
                                    wrap:NO
                  inSpellDocumentWithTag:0
                               wordCount:NULL]
                  .location != NSNotFound;
  if (miss && original.length >= 3)
    add([sp correctionForWordRange:range inString:original language:language inSpellDocumentWithTag:0]);
  BOOL correction = result.count > 0;
  if (!space) {
    for (NSString *w in @[
           @"سلام",     @"خوبی",      @"ممنون",     @"می‌خواهم",
           @"متشکرم",   @"امروز",     @"فردا",      @"لطفاً",
           @"بسیار",    @"دوست",      @"برنامه",    @"می‌توانم",
           @"hello",    @"thanks",    @"tomorrow",  @"please",
           @"meeting",  @"because",   @"beautiful", @"awesome",
           @"welcome",  @"available", @"important", @"message",
           @"probably", @"really",    @"working",   @"together",
           @"could",    @"would",     @"should"
         ])
      if ([w hasPrefix:key])
        add(w);
    if (result.count < 3)
      for (NSString *w in [sp completionsForPartialWordRange:range
                                                    inString:original
                                                    language:language
                                      inSpellDocumentWithTag:0]) {
        add(w);
        if (result.count >= 3)
          break;
      }
  }
  if (miss && result.count < 3 && original.length >= 3)
    for (NSString *w in [sp guessesForWordRange:range
                                       inString:original
                                       language:language
                         inSpellDocumentWithTag:0]) {
      if (!result.count)
        correction = YES;
      add(w);
      if (result.count >= 3)
        break;
    }
  if (!result.count)
    return nil;
  return @{
    @"words" : [result.array subarrayWithRange:NSMakeRange(0, MIN(3, result.count))],
    @"replace" : space ? [original stringByAppendingString:@" "] : original,
    @"type" : correction ? @"Correction" : @"Completion"
  };
}
static id rbRange(CFIndex start, CFIndex length) {
  CFRange r = CFRangeMake(start, length);
  return CFBridgingRelease(AXValueCreate(kAXValueCFRangeType, &r));
}
static NSString *rbFragment(id el, id range) {
  CFTypeRef value = NULL;
  if (AXUIElementCopyParameterizedAttributeValue((__bridge AXUIElementRef)el,
                                                 kAXStringForRangeParameterizedAttribute,
                                                 (__bridge CFTypeRef)range, &value) != kAXErrorSuccess)
    return nil;
  id str = CFBridgingRelease(value);
  return [str isKindOfClass:NSString.class] ? str : nil;
}
static NSDictionary *rbSample(pid_t pid) {
  if (pid != NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier || !AXIsProcessTrusted())
    return nil;
  id app = CFBridgingRelease(AXUIElementCreateApplication(pid));
  AXUIElementSetMessagingTimeout((__bridge AXUIElementRef)app, .075);
  id el = rbAttr(app, @"AXFocusedUIElement");
  if (!el)
    return nil;
  AXUIElementRef field = (__bridge AXUIElementRef)el;
  AXUIElementSetMessagingTimeout(field, .075);
  NSString *role = rbAttr(el, @"AXRole"), *sub = rbAttr(el, @"AXSubrole");
  if (![@[ @"AXTextField", @"AXTextArea", @"AXSearchField" ] containsObject:role ?: @""] ||
      [sub isEqual:@"AXSecureTextField"] || [rbAttr(el, @"AXProtectedContent") boolValue])
    return nil;
  Boolean editable = false, selectable = false;
  if (AXUIElementIsAttributeSettable(field, kAXSelectedTextAttribute, &editable) || !editable ||
      AXUIElementIsAttributeSettable(field, kAXSelectedTextRangeAttribute, &selectable) || !selectable)
    return nil;
  id position = rbAttr(el, @"AXSelectedTextRange");
  CFRange r;
  if (!position || CFGetTypeID((__bridge CFTypeRef)position) != AXValueGetTypeID() ||
      !AXValueGetValue((__bridge AXValueRef)position, kAXValueCFRangeType, &r) || r.length || r.location < 2)
    return nil;
  NSNumber *count = rbAttr(el, @"AXNumberOfCharacters");
  if (!count || r.location > count.integerValue)
    return nil;
  if (r.location < count.integerValue) {
    NSString *after = rbFragment(el, rbRange(r.location, 1));
    if (after.length != 1 ||
        [after rangeOfCharacterFromSet:NSCharacterSet.whitespaceAndNewlineCharacterSet].location ==
            NSNotFound)
      return nil;
  }
  CFIndex length = MIN(48, r.location);
  NSString *prefix = rbFragment(el, rbRange(r.location - length, length));
  if (prefix.length != length)
    return nil;
  return @{
    @"length" : count,
    @"field" : el,
    @"caret" : @(r.location),
    @"prefix" : prefix,
    @"pid" : @(pid),
    @"atEnd" : @(r.location == count.integerValue)
  };
}
// A stale caret is normal while typing. Only genuine write failures count against an app.
typedef NS_ENUM(NSInteger, RBWriteResult) { RBWriteStale, RBWriteRejected, RBWriteOK };
static BOOL rbRangeMatches(id field, CFRange wanted) {
  id value = rbAttr(field, @"AXSelectedTextRange");
  CFRange selected;
  return value && CFGetTypeID((__bridge CFTypeRef)value) == AXValueGetTypeID() &&
         AXValueGetValue((__bridge AXValueRef)value, kAXValueCFRangeType, &selected) &&
         selected.location == wanted.location && selected.length == wanted.length;
}
static BOOL rbStillFocused(NSDictionary *sample) {
  pid_t pid = [sample[@"pid"] intValue];
  if (pid != NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier)
    return NO;
  id app = CFBridgingRelease(AXUIElementCreateApplication(pid));
  AXUIElementSetMessagingTimeout((__bridge AXUIElementRef)app, .075);
  id current = rbAttr(app, @"AXFocusedUIElement");
  return [current isEqual:sample[@"field"]] &&
         ![rbAttr(current, @"AXSubrole") isEqual:@"AXSecureTextField"] &&
         ![rbAttr(current, @"AXProtectedContent") boolValue];
}
static RBWriteResult rbReplace(NSDictionary *sample, NSString *replace, NSString *text) {
  if (!sample || !replace || !text || ![rbSample([sample[@"pid"] intValue]) isEqual:sample] ||
      (replace.length && ![sample[@"prefix"] hasSuffix:replace]))
    return RBWriteStale;
  NSInteger cursor = [sample[@"caret"] integerValue];
  if (cursor < (NSInteger)replace.length)
    return RBWriteStale;
  CFRange wanted = CFRangeMake(cursor - replace.length, replace.length);
  AXUIElementRef el = (__bridge AXUIElementRef)sample[@"field"];
  id range = rbRange(wanted.location, wanted.length);
  if (!rbStillFocused(sample) || !rbRangeMatches(sample[@"field"], CFRangeMake(cursor, 0)))
    return RBWriteStale;
  if (wanted.length &&
      AXUIElementSetAttributeValue(el, kAXSelectedTextRangeAttribute, (__bridge CFTypeRef)range))
    return RBWriteRejected;
  // Never read a newly selected range unless it is the exact short range we just requested.
  if (!rbRangeMatches(sample[@"field"], wanted) || !rbStillFocused(sample) ||
      (wanted.length && ![rbFragment(sample[@"field"], range) isEqual:replace]))
    return RBWriteStale;
  if (AXUIElementSetAttributeValue(el, kAXSelectedTextAttribute, (__bridge CFTypeRef)text)) {
    if (rbRangeMatches(sample[@"field"], wanted) && rbStillFocused(sample)) {
      id restore = rbRange(cursor, 0);
      AXUIElementSetAttributeValue(el, kAXSelectedTextRangeAttribute, (__bridge CFTypeRef)restore);
    }
    return RBWriteRejected;
  }
  return RBWriteOK;
}
static NSString *rbInsertion(NSDictionary *sample, NSDictionary *info, NSString *choice, BOOL spacing) {
  if (!sample || ![info[@"words"] containsObject:choice])
    return nil;
  return (spacing && [sample[@"atEnd"] boolValue]) || [info[@"replace"] hasSuffix:@" "]
             ? [choice stringByAppendingString:@" "]
             : choice;
}
// Retain the replaced token and expected short caret sample only until the next edit, focus change or
// timeout.
static NSDictionary *rbUndoRecord(NSDictionary *before, NSString *old, NSString *inserted, double time) {
  NSString *prefix = before[@"prefix"];
  if (!prefix || !old || !inserted.length || inserted.length > 48 || (old.length && ![prefix hasSuffix:old]))
    return nil;
  NSInteger delta = (NSInteger)inserted.length - (NSInteger)old.length;
  NSString *tail = [[prefix substringToIndex:prefix.length - old.length] stringByAppendingString:inserted];
  if (tail.length > 48)
    tail = [tail substringFromIndex:tail.length - 48];
  return @{
    @"pid" : before[@"pid"],
    @"field" : before[@"field"],
    @"length" : @([before[@"length"] integerValue] + delta),
    @"caret" : @([before[@"caret"] integerValue] + delta),
    @"tail" : tail,
    @"old" : old,
    @"inserted" : inserted,
    @"until" : @(time + 8)
  };
}
static BOOL rbUndoMatches(NSDictionary *undo, NSDictionary *sample, double time) {
  return sample && undo && time < [undo[@"until"] doubleValue] && [undo[@"pid"] isEqual:sample[@"pid"]] &&
         [undo[@"field"] isEqual:sample[@"field"]] && [undo[@"length"] isEqual:sample[@"length"]] &&
         [undo[@"caret"] isEqual:sample[@"caret"]] && [sample[@"prefix"] hasSuffix:undo[@"tail"]];
}
