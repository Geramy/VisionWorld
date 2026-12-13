#include <VWFrameTimes/Shaders/CommandRecorder.hpp>

#import <objc/runtime.h>

#include <memory>
#include <mutex>
#include <string_view>

using vw::frame_times::RecordedCall;
using vw::frame_times::RecordedStep;

namespace {

/// The app draws on more than one thread while it starts.
struct Recording {
    std::mutex mutex{};
    bool is_on = false;
    std::vector<std::shared_ptr<RecordedStep>> steps{};
};

Recording& recording() {
    static Recording all;
    return all;
}

/// Before the arguments of a method come the object and the method.
constexpr NSUInteger kHidden = 2;

}  // namespace

@interface VWRecordedObject : NSProxy
@end

@implementation VWRecordedObject {
    id _object;
    /// Nil for a command buffer.
    std::shared_ptr<RecordedStep> _step;
}

+ (id)record:(id)object into:(std::shared_ptr<RecordedStep>)step {
    VWRecordedObject* recorded = [self alloc];
    recorded->_object = object;
    recorded->_step = std::move(step);
    return recorded;
}

- (NSMethodSignature*)methodSignatureForSelector:(SEL)selector {
    return [_object methodSignatureForSelector:selector];
}

- (BOOL)respondsToSelector:(SEL)selector {
    return [_object respondsToSelector:selector];
}

- (void)forwardInvocation:(NSInvocation*)call {
    const std::string_view name{sel_getName(call.selector)};
    if (_step == nullptr) {
        [call invokeWithTarget:_object];
        if (name.find("CommandEncoder") != std::string_view::npos) {
            [self record_encoder_of:call];
        }
        return;
    }
    const bool is_told = name.starts_with("set") || name.starts_with("draw") || name.starts_with("dispatch") ||
                         name.starts_with("use") || name.starts_with("copy") || name.starts_with("generate") ||
                         name.starts_with("fill") || name.starts_with("optimize") || name.starts_with("memoryBarrier");
    if (is_told && name != "setLabel:") {
        _step->calls.push_back(RecordedCall::copy(call));
    }
    [call invokeWithTarget:_object];
}

- (void)record_encoder_of:(NSInvocation*)call {
    __unsafe_unretained id encoder = nil;
    [call getReturnValue:&encoder];
    if (encoder == nil) {
        return;
    }
    auto step = std::make_shared<RecordedStep>();
    const std::string_view name{sel_getName(call.selector)};
    if (name.starts_with("render")) {
        __unsafe_unretained MTLRenderPassDescriptor* pass = nil;
        [call getArgument:&pass atIndex:kHidden];
        step->pass = [pass copy];
    }
    step->kind = name.starts_with("render")    ? RecordedStep::Kind::Render
                 : name.starts_with("compute") ? RecordedStep::Kind::Compute
                                               : RecordedStep::Kind::Copy;
    {
        const std::lock_guard lock{recording().mutex};
        recording().steps.push_back(step);
    }
    // The caller does not own what it is given.
    __unsafe_unretained id result =
        (__bridge id)CFAutorelease(CFBridgingRetain([VWRecordedObject record:encoder into:std::move(step)]));
    [call setReturnValue:&result];
}

@end

namespace vw::frame_times {

void CommandRecorder::watch(id<MTLDevice> device) {
    using Make = id (*)(id, SEL);
    const SEL name = @selector(commandBuffer);
    Method method = class_getInstanceMethod(object_getClass([device newCommandQueue]), name);
    const auto make = reinterpret_cast<Make>(method_getImplementation(method));
    method_setImplementation(method, imp_implementationWithBlock(^id(id self) {
        id commands = make(self, name);
        const std::lock_guard lock{recording().mutex};
        return recording().is_on ? [VWRecordedObject record:commands into:nullptr] : commands;
    }));
}

void CommandRecorder::start() {
    const std::lock_guard lock{recording().mutex};
    recording().is_on = true;
    recording().steps.clear();
}

std::vector<RecordedStep> CommandRecorder::stop() {
    const std::lock_guard lock{recording().mutex};
    recording().is_on = false;
    std::vector<RecordedStep> steps;
    for (const auto& step : recording().steps) {
        steps.push_back(*step);
    }
    recording().steps.clear();
    return steps;
}

}  // namespace vw::frame_times
