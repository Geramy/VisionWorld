#include <VWFrameTimes/Work/CountedCommands.hpp>

#include <algorithm>

using vw::frame_times::DrawnWork;

namespace {

/// The number that a method is given under this name, or `missing`.
NSUInteger number_named(NSString* name, NSInvocation* call, NSUInteger missing) {
    const auto place = [[NSStringFromSelector(call.selector) componentsSeparatedByString:@":"] indexOfObject:name];
    if (place == NSNotFound) {
        return missing;
    }
    // Before them come the object and the method.
    constexpr NSUInteger kHidden = 2;
    NSUInteger number = 0;
    [call getArgument:&number atIndex:static_cast<NSInteger>(place + kHidden)];
    return number;
}

std::size_t triangles_of(NSInvocation* call) {
    const auto type = static_cast<MTLPrimitiveType>(
        number_named(@"drawPrimitives", call, number_named(@"drawIndexedPrimitives", call, MTLPrimitiveTypePoint)));
    const auto points = number_named(@"vertexCount", call, number_named(@"indexCount", call, 0));
    const auto times = number_named(@"instanceCount", call, 1);
    switch (type) {
        case MTLPrimitiveTypeTriangle: return points / 3 * times;
        case MTLPrimitiveTypeTriangleStrip: return (std::max<NSUInteger>(points, 2) - 2) * times;
        default: return 0;
    }
}

}  // namespace

@interface VWCountedObject : NSProxy
@end

@implementation VWCountedObject {
    id _object;
    DrawnWork* _work;
}

+ (instancetype)count:(id)object into:(DrawnWork*)work {
    VWCountedObject* counted = [self alloc];
    counted->_object = object;
    counted->_work = work;
    return counted;
}

- (NSMethodSignature*)methodSignatureForSelector:(SEL)selector {
    return [_object methodSignatureForSelector:selector];
}

- (BOOL)respondsToSelector:(SEL)selector {
    return [_object respondsToSelector:selector];
}

- (void)forwardInvocation:(NSInvocation*)call {
    NSString* name = NSStringFromSelector(call.selector);
    [call invokeWithTarget:_object];
    if ([name hasPrefix:@"draw"]) {
        _work->draws += 1;
        _work->triangles += triangles_of(call);
    } else if ([name hasPrefix:@"set"] && [name containsString:@"Bytes:length:"]) {
        _work->bytes += number_named(@"length", call, 0);
    } else if ([name containsString:@"CommandEncoder"]) {
        __unsafe_unretained id encoder = nil;
        [call getReturnValue:&encoder];
        if (encoder != nil) {
            VWCountedObject* counted = [VWCountedObject count:encoder into:_work];
            // The caller does not own what it is given.
            __unsafe_unretained id result = (__bridge id)CFAutorelease(CFBridgingRetain(counted));
            [call setReturnValue:&result];
        }
    }
}

@end

namespace vw::frame_times {

id<MTLCommandBuffer> counted(id<MTLCommandBuffer> commands, DrawnWork& work) {
    return static_cast<id<MTLCommandBuffer>>([VWCountedObject count:commands into:&work]);
}

}  // namespace vw::frame_times
