// Resolve the safety gap in physical coordinates. No active view intersects it.
static NSArray<NSValue *> *framesFor(NSArray *ids, NSDictionary *actions, NSArray *pins, CGFloat gap,
                                     CGFloat width, CGFloat percent, CGFloat grid, BOOL reversed) {
  int count = (int)ids.count;
  if (!count)
    return @[];
  double x0 = round((994 - width) * percent / 100), x1 = x0 + width;
  CGFloat available = 994 - width;
  NSInteger boundary = width ? round(count * x0 / available) : count;
  if (x0 < 40)
    boundary = 0;
  if (994 - x1 < 40 && width)
    boundary = count;
  if (!width) {
    x0 = 994;
    boundary = count;
  }
  NSMutableArray *result = [NSMutableArray array];
  for (int side = 0; side < 2; side++) {
    NSInteger start = side ? boundary : 0, end = side ? count : boundary;
    if (end <= start)
      continue;
    double left = side ? x1 : 0, right = side ? 994 : x0;
    int n = (int)(end - start);
    double gapSize = MIN(gap, (right - left) / (n * 3)), usable = right - left - gapSize * (n - 1);
    double weight = 0, totalFixed = 0;
    NSMutableArray *fixed = [NSMutableArray array];
    for (NSInteger j = start; j < end; j++) {
      NSString *uid = ids[j];
      BOOL pin = [pins containsObject:uid];
      double value = MAX(.5, [actions[uid][@"w"] doubleValue]);
      BOOL anchor = (pin || ((reversed ? j == count - 1 : j == 0) && pins.count));
      CGFloat points = anchor ? (pin ? MIN(150, MAX(64, 72 * value)) : 48) : 0;
      [fixed addObject:@(points)];
      totalFixed += points;
      if (!anchor)
        weight += value;
    }
    double ratio = totalFixed ? MIN(1, MAX(.1, (usable - weight * 13) / totalFixed)) : 1;
    double scale = weight ? (usable - totalFixed * ratio) / weight : 0;
    double x = left, last = left;
    for (int j = 0; j < n; j++) {
      double points = [fixed[j] doubleValue],
             item = points ? points * ratio : MAX(.5, [actions[ids[j + start]][@"w"] doubleValue]) * scale;
      x += item;
      double to = x;
      if (!points && grid > 0 && item > grid * 2)
        to = MIN(right, round((x - left) / grid) * grid + left);
      if (j == n - 1)
        to = right;
      to = MIN(right, MAX(last + 1, to));
      [result
          addObject:[NSValue valueWithRect:NSMakeRect(round(last), 0, MAX(1, round(to) - round(last)), 30)]];
      last = to + gapSize;
      x += gapSize;
    }
  }
  return result;
}
