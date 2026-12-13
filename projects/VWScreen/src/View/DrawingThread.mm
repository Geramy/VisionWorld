#import <VWScreen/View/DrawingThread.h>

@interface VWDrawingThread () <CAMetalDisplayLinkDelegate>
@end

@implementation VWDrawingThread {
    NSThread* _thread;
    NSCondition* _changed;
    VWPaint _paint;
    CAMetalDisplayLink* _link;
    /// Guarded by _changed.
    BOOL _isPaused;
    BOOL _isEnding;
    BOOL _hasEnded;
}

- (instancetype)initWithLayer:(CAMetalLayer*)layer painter:(VWPaint (^)(void))painter {
    if (self = [super init]) {
        _changed = [NSCondition new];
        _thread = [[NSThread alloc] initWithBlock:^{
            [self drawInto:layer painter:painter];
        }];
        _thread.name = @"World";
        // The system gives only 512 KB, which one careless object can fill.
        _thread.stackSize = 4 * 1024 * 1024;
        _thread.qualityOfService = NSQualityOfServiceUserInteractive;
        [_thread start];
    }
    return self;
}

- (void)drawInto:(CAMetalLayer*)layer painter:(VWPaint (^)(void))painter {
    @autoreleasepool {
        _paint = painter();
        _link = [[CAMetalDisplayLink alloc] initWithMetalLayer:layer];
        _link.delegate = self;
        // Two would show the player's own movements one frame later.
        _link.preferredFrameLatency = 1;
        [_link addToRunLoop:NSRunLoop.currentRunLoop forMode:NSDefaultRunLoopMode];
    }
    while (!self.isEnding) {
        @autoreleasepool {
            _link.paused = self.isPaused;
            [NSRunLoop.currentRunLoop runMode:NSDefaultRunLoopMode
                                   beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.1]];
        }
    }
    @autoreleasepool {
        [_link invalidate];
        _link = nil;
        _paint = nil;
    }
    [_changed lock];
    _hasEnded = YES;
    [_changed broadcast];
    [_changed unlock];
}

- (void)metalDisplayLink:(CAMetalDisplayLink*)link
             needsUpdate:(CAMetalDisplayLinkUpdate*)update {
    _paint(update.drawable, update.targetPresentationTimestamp);
}

- (void)finish {
    [_changed lock];
    _isEnding = YES;
    while (!_hasEnded) {
        [_changed wait];
    }
    [_changed unlock];
}

- (BOOL)isEnding {
    [_changed lock];
    const BOOL isEnding = _isEnding;
    [_changed unlock];
    return isEnding;
}

- (BOOL)isPaused {
    [_changed lock];
    const BOOL isPaused = _isPaused;
    [_changed unlock];
    return isPaused;
}

- (void)setIsPaused:(BOOL)isPaused {
    [_changed lock];
    _isPaused = isPaused;
    [_changed unlock];
}

@end
