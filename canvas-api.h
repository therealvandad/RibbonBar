// The canvas owns pixels. AppKit children keep their touch and accessibility semantics.
@interface RBCanvas : NSView
@property NSDictionary *style;
@property NSString *sceneName;
@property NSImage *outgoing;
@property BOOL reduced, active, composing, readable;
@property(copy) void (^miss)(void);
@property NSTimer *frames;
@property double downX, lastPress, changed, speed, origin;
@property NSString *transition;
- (void)prepare:(NSDictionary *)cfg name:(NSString *)name reduced:(BOOL)reduce;
- (void)touchAt:(CGFloat)x;
- (void)paintScene;
@end
static RBCanvas *canvasOf(NSView *v) { return [v isKindOfClass:RBCanvas.class] ? (RBCanvas *)v : nil; }
static BOOL painted(NSView *v) { return canvasOf(v.superview).active; }
