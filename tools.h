static NSString *convertText(int n, NSString *s) {
  NSArray *lines = [s componentsSeparatedByString:@"\n"];
  NSMutableArray *out = [NSMutableArray array];
  if (n == 31 && s.length) {
    NSRange r = [s rangeOfComposedCharacterSequenceAtIndex:0];
    return [[[s substringWithRange:r] uppercaseString]
        stringByAppendingString:[[s substringFromIndex:NSMaxRange(r)] lowercaseString]];
  }
  if (n == 39 || n == 40 || n == 45) {
    NSString *pattern = n == 39 ? @"[^\\p{L}\\p{N}]+" : n == 40 ? @"(?m)[ \\t]+$" : @"[ً-ْٰ]";
    NSString *v =
        [(n == 39 ? s.lowercaseString : s) stringByReplacingOccurrencesOfString:pattern
                                                                     withString:n == 39 ? @"-" : @""
                                                                        options:NSRegularExpressionSearch
                                                                          range:NSMakeRange(0, s.length)];
    return n == 39
               ? [v stringByTrimmingCharactersInSet:[NSCharacterSet characterSetWithCharactersInString:@"-"]]
               : v;
  }
  if (n >= 34 && n <= 38) {
    NSString *longest = @"";
    for (NSString *l in lines) {
      if (l.length > longest.length)
        longest = l;
      if (![l stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet].length)
        continue;
      [out addObject:n == 35   ? [@"- " stringByAppendingString:l]
                     : n == 36 ? [NSString stringWithFormat:@"%lu. %@", out.count + 1, l]
                               : l];
    }
    return n == 34 ? longest : [out componentsJoinedByString:n == 38 ? @"\n\n" : @"\n"];
  }
  if (n == 46)
    return [s stringByReplacingOccurrencesOfString:@" " withString:@"‌"];
  if (n == 49)
    return [s stringByReplacingOccurrencesOfString:@"٬" withString:@","];
  if (n >= 41 && n <= 48) {
    NSString *src = n == 41   ? @"٠١٢٣٤٥٦٧٨٩"
                    : n == 47 ? @"0123456789"
                    : n == 43 ? @",;?"
                    : n == 44 ? @"،؛؟"
                              : @"٫.";
    NSString *dst = n == 43 ? @"،؛؟" : n == 44 ? @",;?" : n == 48 ? @".٫" : @"۰۱۲۳۴۵۶۷۸۹";
    NSMutableString *r = [NSMutableString string];
    for (int i = 0; i < s.length; i++) {
      NSString *z = [s substringWithRange:NSMakeRange(i, 1)];
      NSInteger j = [src rangeOfString:z].location;
      [r appendString:j == NSNotFound ? z : [dst substringWithRange:NSMakeRange(j, 1)]];
    }
    return r;
  }
  if (n == 51 || n == 52) {
    id json = [NSJSONSerialization JSONObjectWithData:[s dataUsingEncoding:4]
                                              options:NSJSONReadingFragmentsAllowed
                                                error:nil];
    if (!json)
      return nil;
    NSData *d =
        [NSJSONSerialization dataWithJSONObject:json
                                        options:NSJSONWritingFragmentsAllowed | NSJSONWritingSortedKeys |
                                                (n == 51 ? NSJSONWritingPrettyPrinted : 0)
                                          error:nil];
    return [[NSString alloc] initWithData:d encoding:4];
  }
  if (n == 58) {
    NSString *h =
        [s stringByTrimmingCharactersInSet:[NSCharacterSet characterSetWithCharactersInString:@"# \n"]];
    unsigned a;
    NSScanner *sc = [NSScanner scannerWithString:h];
    if (h.length != 6 || ![sc scanHexInt:&a] || !sc.atEnd)
      return nil;
    return [NSString stringWithFormat:@"rgb(%u, %u, %u)", a >> 16, (a >> 8) & 255, a & 255];
  }
  if (n == 59)
    return [NSString stringWithFormat:@"```\n%@\n```", s];
  return nil;
}
@interface Ribbon ()
@property NSMutableArray *recents, *tasks, *cards;
@property NSString *lastPage, *savedClip, *repo;
@property NSDictionary *completed;
@property int taskIndex, cardIndex, correct, attempts;
@property BOOL flipped;
@end
