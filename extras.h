#import <AVFoundation/AVFoundation.h>
#import <CoreAudio/CoreAudio.h>
#import <IOKit/IOKitLib.h>
#import <arpa/inet.h>
#import <ifaddrs.h>
#import <net/if.h>
static float level(BOOL light, BOOL write, float val) {
  if (light) {
    static void *ds;
    if (!ds)
      ds = dlopen("/System/Library/PrivateFrameworks/DisplayServices.framework/DisplayServices", RTLD_LAZY);
    int (*get)(CGDirectDisplayID, float *) = dlsym(ds, "DisplayServicesGetBrightness");
    int (*set)(CGDirectDisplayID, float) = dlsym(ds, "DisplayServicesSetBrightness");
    if (!set || !get)
      return -1;
    CGDirectDisplayID ids[16];
    uint32_t count = 0;
    CGGetOnlineDisplayList(16, ids, &count);
    for (int i = 0; i < count; i++)
      if (CGDisplayIsBuiltin(ids[i]))
        return (write ? set(ids[i], val) : get(ids[i], &val)) ? -1 : val;
    return -1;
  }
  AudioObjectPropertyAddress addr = {kAudioHardwarePropertyDefaultOutputDevice,
                                     kAudioObjectPropertyScopeGlobal, 0};
  AudioDeviceID dev;
  UInt32 n = sizeof(dev);
  if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &addr, 0, NULL, &n, &dev))
    return -1;
  addr.mScope = kAudioDevicePropertyScopeOutput;
  addr.mSelector = kAudioHardwareServiceDeviceProperty_VirtualMainVolume;
  return (write ? AudioObjectSetPropertyData(dev, &addr, 0, NULL, 4, &val)
                : AudioObjectGetPropertyData(dev, &addr, 0, NULL, &n, &val))
             ? -1
             : val;
}
static void network(NSMutableDictionary *v) {
  struct ifaddrs *list;
  if (getifaddrs(&list))
    return;
  static double rx, tx, stamp;
  double a = 0, b = 0, t = now();
  NSString *ip = @"Offline";
  for (struct ifaddrs *i = list; i; i = i->ifa_next) {
    if (!i->ifa_addr || strncmp(i->ifa_name, "en", 2) || !(i->ifa_flags & IFF_UP))
      continue;
    if (i->ifa_addr->sa_family == AF_LINK && i->ifa_data) {
      struct if_data *d = i->ifa_data;
      a += d->ifi_ibytes;
      b += d->ifi_obytes;
    }
    if (i->ifa_addr->sa_family == AF_INET)
      ip = @(inet_ntoa(((struct sockaddr_in *)i->ifa_addr)->sin_addr));
  }
  freeifaddrs(list);
  v[@"live7"] = ip;
  if (stamp && t > stamp) {
    v[@"live5"] = [NSString stringWithFormat:@"↓ %.1f KB/s", MAX(0, a - rx) / (t - stamp) / 1000];
    v[@"live6"] = [NSString stringWithFormat:@"↑ %.1f KB/s", MAX(0, b - tx) / (t - stamp) / 1000];
  }
  stamp = t;
  rx = a;
  tx = b;
}
static void powerInfo(NSMutableDictionary *v) {
  io_service_t s = IOServiceGetMatchingService(kIOMainPortDefault, IOServiceMatching("AppleSmartBattery"));
  if (!s)
    return;
  id cycles = CFBridgingRelease(IORegistryEntryCreateCFProperty(s, CFSTR("CycleCount"), NULL, 0));
  id charge = CFBridgingRelease(IORegistryEntryCreateCFProperty(s, CFSTR("IsCharging"), NULL, 0));
  id ac = CFBridgingRelease(IORegistryEntryCreateCFProperty(s, CFSTR("ExternalConnected"), NULL, 0));
  v[@"live8"] = [NSString stringWithFormat:@"%@ cycles", cycles ?: @"—"];
  v[@"live9"] = [charge boolValue] ? @"Charging" : [ac boolValue] ? @"Plugged • idle" : @"Unplugged";
  v[@"live10"] = [ac boolValue] ? @"Plugged in" : @"Battery power";
  IOObjectRelease(s);
}
static void tone(int note) {
  static AVAudioEngine *engine;
  static AVAudioPlayerNode *player;
  static AVAudioFormat *format;
  if (!engine) {
    engine = [AVAudioEngine new];
    player = [AVAudioPlayerNode new];
    format = [[AVAudioFormat alloc] initStandardFormatWithSampleRate:44100 channels:1];
    [engine attachNode:player];
    if (@available(macOS 27.0, *))
      [engine connect:player to:engine.mainMixerNode format:format error:nil];
    else
      [engine connect:player to:engine.mainMixerNode format:format];
  }
  if (!engine.running && ![engine startAndReturnError:nil])
    return;
  AVAudioPCMBuffer *b = [[AVAudioPCMBuffer alloc] initWithPCMFormat:format frameCapacity:17640];
  b.frameLength = 17640;
  double f = 261.625565 * pow(2, note / 12.);
  for (int i = 0; i < 17640; i++) {
    double t = i / 44100., p = t * f * 2 * M_PI;
    b.floatChannelData[0][i] =
        .15 * (sin(p) + .22 * sin(2 * p)) * exp(-9 * t) * MIN(1, t * 150) * MIN(1, (.4 - t) * 100);
  }
  [player scheduleBuffer:b atTime:nil options:AVAudioPlayerNodeBufferInterrupts completionHandler:nil];
  if (@available(macOS 27.0, *))
    [player playAndReturnError:nil];
  else
    [player play];
}
