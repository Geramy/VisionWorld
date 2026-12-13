#include <VWFrameTimes/Shaders/RecordedSteps.hpp>

#import <objc/runtime.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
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

bool has(std::string_view name, std::string_view part) { return name.find(part) != std::string_view::npos; }

/// Before the named arguments come the object and the method.
constexpr NSUInteger kHidden = 2;

NSInteger place_of(NSString* name, NSInvocation* call) {
    const auto place = [[NSStringFromSelector(call.selector) componentsSeparatedByString:@":"] indexOfObject:name];
    return place == NSNotFound ? -1 : static_cast<NSInteger>(place + kHidden);
}

template <typename Value>
Value argument(NSString* name, NSInvocation* call, Value missing) {
    const auto place = place_of(name, call);
    if (place >= 0) {
        [call getArgument:&missing atIndex:place];
    }
    return missing;
}

std::size_t points_of(NSInvocation* call) {
    const auto corners = argument<NSUInteger>(@"vertexCount", call, argument<NSUInteger>(@"indexCount", call, 0));
    return corners * argument<NSUInteger>(@"instanceCount", call, 1);
}

std::size_t size_of(MTLSize size) { return size.width * size.height * size.depth; }

/// How many bytes the pointer at `place` leads to, or 0 if that is not known.
std::size_t bytes_at(NSInteger place, NSInvocation* call) {
    const std::string_view name{sel_getName(call.selector)};
    const auto count = argument<NSUInteger>(@"count", call, 1);
    if (has(name, "Bytes:length:")) {
        return argument<NSUInteger>(@"length", call, 0);
    }
    if (name.starts_with("setViewport")) {
        return count * sizeof(MTLViewport);
    }
    if (name.starts_with("setScissorRect")) {
        return count * sizeof(MTLScissorRect);
    }
    if (name.starts_with("setVertexAmplificationCount")) {
        NSUInteger views = 0;
        [call getArgument:&views atIndex:kHidden];
        return views * sizeof(MTLVertexAmplificationViewMapping);
    }
    if (has(name, "s:offsets:withRange:") && place == kHidden + 1) {
        return argument<NSRange>(@"withRange", call, {}).length * sizeof(NSUInteger);
    }
    return 0;
}

bool is_list_of_objects(NSInvocation* call) {
    const std::string_view name{sel_getName(call.selector)};
    return name.ends_with("s:withRange:") || has(name, "s:offsets:withRange:") || name.starts_with("useResources:") ||
           name.starts_with("useHeaps:");
}

/// The same call once more, which keeps what it points to.
RecordedCall copy(NSInvocation* call) {
    NSMethodSignature* signature = call.methodSignature;
    NSInvocation* again = [NSInvocation invocationWithMethodSignature:signature];
    again.selector = call.selector;
    RecordedCall recorded{.call = again};
    for (NSUInteger i = kHidden; i < signature.numberOfArguments; ++i) {
        NSUInteger size = 0;
        const char* type = [signature getArgumentTypeAtIndex:i];
        NSGetSizeAndAlignment(type, &size, nullptr);
        NSMutableData* value = [NSMutableData dataWithLength:size];
        [call getArgument:value.mutableBytes atIndex:static_cast<NSInteger>(i)];
        [again setArgument:value.mutableBytes atIndex:static_cast<NSInteger>(i)];
        if (std::string_view{type}.find('^') > 1) {  // a constant pointer begins with r
            continue;
        }
        const void* pointer = *static_cast<const void* const*>(value.bytes);
        if (pointer == nullptr) {
            continue;
        }
        if (i == kHidden && is_list_of_objects(call)) {
            const auto range = argument<NSRange>(@"withRange", call, {0, argument<NSUInteger>(@"count", call, 0)});
            NSMutableData* list = [NSMutableData dataWithBytes:pointer length:range.length * sizeof(void*)];
            NSMutableArray* objects = [NSMutableArray array];
            for (NSUInteger k = 0; k < range.length; ++k) {
                if (id object = (__bridge id) static_cast<void* const*>(list.bytes)[k]) {
                    [objects addObject:object];
                }
            }
            recorded.objects = @[objects, list];
            const void* kept = list.bytes;
            [again setArgument:&kept atIndex:static_cast<NSInteger>(i)];
            continue;
        }
        const auto length = bytes_at(static_cast<NSInteger>(i), call);
        if (length == 0) {
            std::fprintf(stderr, "Nobody knows how much %s points to: add it to RecordedSteps.mm\n",
                         sel_getName(call.selector));
            std::exit(EXIT_FAILURE);
        }
        recorded.bytes = [NSData dataWithBytes:pointer length:length];
        const void* kept = recorded.bytes.bytes;
        [again setArgument:&kept atIndex:static_cast<NSInteger>(i)];
    }
    [again retainArguments];
    return recorded;
}

}  // namespace

@interface VWRecordedObject : NSProxy
@end

@implementation VWRecordedObject {
    id _object;
    /// Nil for a command buffer.
    std::shared_ptr<RecordedStep> _step;
    NSUInteger _group;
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
        if (has(name, "CommandEncoder")) {
            [self record_encoder_of:call];
        }
        return;
    }
    using enum RecordedCall::Kind;
    const bool is_told = name.starts_with("set") || name.starts_with("draw") || name.starts_with("dispatch") ||
                         name.starts_with("use") || name.starts_with("copy") || name.starts_with("generate") ||
                         name.starts_with("fill") || name.starts_with("optimize") || name.starts_with("memoryBarrier");
    if (is_told && name != "setLabel:") {
        auto recorded = copy(call);
        __unsafe_unretained id first = nil;
        if (name == "setRenderPipelineState:" || name == "setComputePipelineState:" || name == "setDepthStencilState:") {
            [call getArgument:&first atIndex:kHidden];
            recorded.state = first;
            recorded.kind = name.starts_with("setDepth") ? Depth : Pipeline;
            _group = recorded.kind == Pipeline && name.starts_with("setCompute") ? 1 : _group;
        } else if (name.starts_with("draw")) {
            recorded.kind = Draw;
            recorded.points = points_of(call);
        } else if (name.starts_with("dispatch")) {
            recorded.kind = Dispatch;
            MTLSize groups{};
            MTLSize each{1, 1, 1};
            [call getArgument:&groups atIndex:kHidden];
            if (name.starts_with("dispatchThreadgroups:")) {
                each = argument<MTLSize>(@"threadsPerThreadgroup", call, each);
            }
            recorded.points = size_of(groups) * size_of(each);
        } else if (name.starts_with("setScissor")) {
            recorded.kind = Scissor;
        }
        _step->calls.push_back(std::move(recorded));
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
