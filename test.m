#define main ribbon_main
#import "main.m"
#undef main
int main(void) {
  @autoreleasepool {
    assert([convertText(31, @"aBC") isEqual:@"Abc"]);
    assert([convertText(35, @"one\ntwo") isEqual:@"- one\n- two"]);
    assert([convertText(39, @"  Quick brown Fox! ") isEqual:@"quick-brown-fox"]);
    assert([convertText(41, @"٠١٢") isEqual:@"۰۱۲"]);
    assert([convertText(47, @"123") isEqual:@"۱۲۳"]);
    assert([convertText(52, @"[ 1, 2 ]") isEqual:@"[1,2]"]);
    assert(!convertText(51, @"{bad"));
    assert([convertText(58, @"#0012ff") isEqual:@"rgb(0, 18, 255)"]);
    assert([duration(97) isEqual:@"01:37"]);
    pid_t server, strip;
    barProcesses(&server, &strip);
    NSLog(@"Tests passed. Server running %d, Control Strip running %d", server > 0, strip > 0);
  }
  return 0;
}
