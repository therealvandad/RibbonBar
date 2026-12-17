#import <AVKit/AVKit.h>
#import <Carbon/Carbon.h>
#import <EventKit/EventKit.h>
#import <IOKit/hid/IOHIDManager.h>
static NSDictionary *upgrade(NSDictionary *d, NSDictionary *old) {
  if (![old isKindOfClass:NSDictionary.class] || ![old[@"pages"] isKindOfClass:NSDictionary.class] ||
      ![old[@"pages"][@"Home"] isKindOfClass:NSArray.class] ||
      ![old[@"actions"] isKindOfClass:NSDictionary.class])
    return d;
  NSMutableDictionary *r = [d mutableCopy];
  [r addEntriesFromDictionary:old];
  for (NSString *k in @[ @"actions", @"pages", @"prefs" ]) {
    NSMutableDictionary *m = [d[k] mutableCopy];
    if ([old[k] isKindOfClass:NSDictionary.class])
      [m addEntriesFromDictionary:old[k]];
    r[k] = m;
  }
  if (![r[@"looks"] isKindOfClass:NSArray.class] ||
      [r[@"looks"] count] <= [r[@"look"] unsignedIntegerValue] ||
      [r[@"themes"] count] <= [r[@"theme"] unsignedIntegerValue] || [r[@"limit"] intValue] < 1)
    return d;
  r[@"version"] = @2;
  return r;
}
static BOOL storeConfig(NSDictionary *cfg) {
  NSFileManager *f = NSFileManager.defaultManager;
  NSData *next = [NSJSONSerialization dataWithJSONObject:cfg options:0 error:nil];
  if (!next)
    return NO;
  NSData *prior = [NSData dataWithContentsOfFile:path(@"settings.json")];
  if ([prior isEqual:next])
    return YES;
  if (prior && [NSJSONSerialization JSONObjectWithData:prior options:0 error:nil]) {
    for (int i = 3; i > 1; i--) {
      NSData *d = [NSData dataWithContentsOfFile:path([NSString stringWithFormat:@"saved%d.json", i - 1])];
      if (d)
        [d writeToFile:path([NSString stringWithFormat:@"saved%d.json", i]) atomically:YES];
    }
    [prior writeToFile:path(@"saved1.json") atomically:YES];
  } else if (!prior && [f fileExistsAtPath:resource(@"default.json")])
    [[NSData dataWithContentsOfFile:resource(@"default.json")] writeToFile:path(@"saved1.json")
                                                                atomically:YES];
  return [next writeToFile:path(@"settings.json") atomically:YES];
}
static NSArray *audioList(BOOL inputs) {
  AudioObjectPropertyAddress addr = {kAudioHardwarePropertyDevices, kAudioObjectPropertyScopeGlobal, 0};
  UInt32 size = 0;
  if (AudioObjectGetPropertyDataSize(1, &addr, 0, NULL, &size))
    return @[];
  NSMutableData *buf = [NSMutableData dataWithLength:size];
  if (AudioObjectGetPropertyData(1, &addr, 0, NULL, &size, buf.mutableBytes))
    return @[];
  NSMutableArray *out = [NSMutableArray array];
  for (int i = 0; i < size / sizeof(AudioDeviceID); i++) {
    AudioDeviceID dev = ((AudioDeviceID *)buf.bytes)[i];
    UInt32 bytes = 0;
    addr.mSelector = kAudioDevicePropertyStreams;
    addr.mScope = inputs ? kAudioDevicePropertyScopeInput : kAudioDevicePropertyScopeOutput;
    if (AudioObjectGetPropertyDataSize(dev, &addr, 0, NULL, &bytes) || !bytes)
      continue;
    addr.mScope = kAudioObjectPropertyScopeGlobal;
    addr.mSelector = kAudioObjectPropertyName;
    CFStringRef name = NULL;
    bytes = sizeof(name);
    if (AudioObjectGetPropertyData(dev, &addr, 0, NULL, &bytes, &name) || !name)
      continue;
    addr.mSelector = kAudioDevicePropertyDeviceUID;
    CFStringRef uid = NULL;
    bytes = sizeof(uid);
    AudioObjectGetPropertyData(dev, &addr, 0, NULL, &bytes, &uid);
    [out addObject:@{
      @"id" : @(dev),
      @"name" : CFBridgingRelease(name),
      @"key" : uid ? CFBridgingRelease(uid) : [@(dev) stringValue]
    }];
  }
  return out;
}
static NSDictionary *soundDevice(BOOL input) {
  AudioObjectPropertyAddress a = {input ? kAudioHardwarePropertyDefaultInputDevice
                                        : kAudioHardwarePropertyDefaultOutputDevice,
                                  kAudioObjectPropertyScopeGlobal, 0};
  AudioDeviceID current = 0;
  UInt32 n = sizeof(current);
  AudioObjectGetPropertyData(1, &a, 0, NULL, &n, &current);
  for (NSDictionary *q in audioList(input))
    if ([q[@"id"] unsignedIntValue] == current)
      return q;
  return nil;
}
static NSString *accessoryLevels(int threshold, BOOL lowOnly) {
  NSMutableArray *names = [NSMutableArray array];
  io_iterator_t iter = 0;
  if (IOServiceGetMatchingServices(kIOMainPortDefault, IOServiceMatching("IOHIDDevice"), &iter) ==
      KERN_SUCCESS) {
    io_object_t item;
    while ((item = IOIteratorNext(iter))) {
      NSNumber *value =
          CFBridgingRelease(IORegistryEntryCreateCFProperty(item, CFSTR("BatteryPercent"), NULL, 0));
      if ([value isKindOfClass:NSNumber.class] && (!lowOnly || value.intValue <= threshold)) {
        NSString *name = CFBridgingRelease(IORegistryEntryCreateCFProperty(item, CFSTR("Product"), NULL, 0));
        NSString *r = [NSString stringWithFormat:@"%@ %@%%", name ?: @"Accessory", value];
        if (![names containsObject:r])
          [names addObject:r];
      }
      IOObjectRelease(item);
    }
    IOObjectRelease(iter);
  }
  return [names componentsJoinedByString:@" • "];
}
static NSString *estimate(double seconds) {
  if (seconds <= 0 || !isfinite(seconds))
    return @"Estimating…";
  return [NSString stringWithFormat:@"≈ %.0f–%.0fm", floor(seconds * .85 / 60), ceil(seconds * 1.15 / 60)];
}
static NSString *zoneClock(NSString *zone, double offset) {
  NSDateFormatter *f = [NSDateFormatter new];
  f.timeZone = [NSTimeZone timeZoneWithName:zone] ?: NSTimeZone.localTimeZone;
  f.dateFormat = @"EEE HH:mm z";
  return [f stringFromDate:[NSDate dateWithTimeIntervalSinceNow:offset]];
}
static NSString *readSelection(NSString *insert, BOOL quotes) {
  if (!AXIsProcessTrusted())
    return @"Needs Accessibility";
  AXUIElementRef system = AXUIElementCreateSystemWide();
  CFTypeRef raw = NULL;
  AXUIElementCopyAttributeValue(system, kAXFocusedUIElementAttribute, &raw);
  CFRelease(system);
  if (!raw)
    return @"No editable selection";
  AXUIElementRef element = (AXUIElementRef)raw;
  CFTypeRef value = NULL;
  AXUIElementCopyAttributeValue(element, kAXSelectedTextAttribute, &value);
  NSString *s = CFBridgingRelease(value);
  if (![s isKindOfClass:NSString.class])
    s = @"";
  NSString *result;
  if (quotes) {
    NSLocale *l = NSLocale.currentLocale;
    insert =
        [NSString stringWithFormat:@"%@%@%@", [l objectForKey:NSLocaleQuotationBeginDelimiterKey] ?: @"“", s,
                                   [l objectForKey:NSLocaleQuotationEndDelimiterKey] ?: @"”"];
  }
  if (insert) {
    result = AXUIElementSetAttributeValue(element, kAXSelectedTextAttribute, (__bridge CFTypeRef)insert) ==
                     kAXErrorSuccess
                 ? @"Inserted"
                 : @"Selection is read-only";
  } else {
    __block int words = 0;
    [s enumerateSubstringsInRange:NSMakeRange(0, s.length)
                          options:NSStringEnumerationByWords
                       usingBlock:^(NSString *part, NSRange r, NSRange e, BOOL *stop) {
                         words++;
                       }];
    result = [NSString stringWithFormat:@"%d words", words];
  }
  CFRelease(element);
  return result;
}
static NSString *inputLanguage(BOOL advance) {
  TISInputSourceRef cur = TISCopyCurrentKeyboardInputSource();
  if (!cur)
    return @"—";
  NSString *label = [(__bridge NSString *)TISGetInputSourceProperty(cur, kTISPropertyLocalizedName) copy];
  if (advance) {
    NSArray *all = CFBridgingRelease(TISCreateInputSourceList((__bridge CFDictionaryRef) @{
      (__bridge NSString *)
      kTISPropertyInputSourceCategory : (__bridge NSString *)kTISCategoryKeyboardInputSource,
      (__bridge NSString *)kTISPropertyInputSourceIsSelectCapable : @YES
    },
                                                              false));
    NSUInteger i = [all indexOfObject:(__bridge id)cur];
    if (all.count && i != NSNotFound)
      TISSelectInputSource((__bridge TISInputSourceRef)all[(i + 1) % all.count]);
  }
  CFRelease(cur);
  return label ?: @"—";
}
@interface Ribbon ()
@property NSMutableDictionary *runtime;
@property NSMutableArray *timers, *intervals;
@property NSTimeInterval started, expiry, undoAudio, undoLight, stamp, confirmedAt, mediaA, mediaB;
@property double oldAudio, oldLight, zoneOffset, scale, mediaZoom;
@property NSInteger generation, attempt, testIndex;
@property BOOL masked, safeMode, looping, pausedAutomation;
@property NSString *lastControl, *awaiting, *activeUID, *originalUID, *lastConnect, *agendaLink;
@property NSWindow *mirror, *stage, *shelfWindow;
@property NSStackView *keyboardRow;
@property NSImageView *livePreview;
@property NSProgressIndicator *progress;
@property NSArray *devices, *files, *screens;
@property AVPlayer *player;
@property AVPlayerView *video;
@property EKEventStore *events;
@property NSURL *track;
@property NSColor *accent;
@property AVSpeechSynthesizer *speech;
@end
#define PREF C[@"prefs"]
#define OPT(k) [PREF[@k] boolValue]
#define NUM(k) [PREF[@k] doubleValue]
#define DB NSUserDefaults.standardUserDefaults
