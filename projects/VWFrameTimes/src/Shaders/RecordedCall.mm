#include <VWFrameTimes/Shaders/RecordedCall.hpp>

#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace vw::frame_times {
namespace {

/// Before the named arguments come the object and the method.
constexpr NSUInteger kHidden = 2;

bool has(std::string_view name, std::string_view part) { return name.find(part) != std::string_view::npos; }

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

/// What it does to what comes after it, and how much it draws.
void classify(RecordedCall& recorded, NSInvocation* call) {
    using enum RecordedCall::Kind;
    const std::string_view name{sel_getName(call.selector)};
    if (name == "setRenderPipelineState:" || name == "setComputePipelineState:" || name == "setDepthStencilState:") {
        __unsafe_unretained id state = nil;
        [call getArgument:&state atIndex:kHidden];
        recorded.state = state;
        recorded.kind = name.starts_with("setDepth") ? Depth : Pipeline;
    } else if (name.starts_with("draw")) {
        recorded.kind = Draw;
        recorded.points = points_of(call);
    } else if (name.starts_with("dispatch")) {
        recorded.kind = Dispatch;
        MTLSize groups{};
        [call getArgument:&groups atIndex:kHidden];
        const bool is_groups = name.starts_with("dispatchThreadgroups:");
        recorded.points = size_of(groups) * (is_groups ? size_of(argument<MTLSize>(@"threadsPerThreadgroup", call, {1, 1, 1})) : 1);
    }
}

}  // namespace

RecordedCall RecordedCall::copy(NSInvocation* call) {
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
            std::fprintf(stderr, "Nobody knows how much %s points to: add it to RecordedCall.mm\n",
                         sel_getName(call.selector));
            std::exit(EXIT_FAILURE);
        }
        recorded.bytes = [NSData dataWithBytes:pointer length:length];
        const void* kept = recorded.bytes.bytes;
        [again setArgument:&kept atIndex:static_cast<NSInteger>(i)];
    }
    [again retainArguments];
    classify(recorded, call);
    return recorded;
}

}  // namespace vw::frame_times
