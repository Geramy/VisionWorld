#include <VWFrameTimes/Shaders/PipelineBook.hpp>

#import <objc/runtime.h>

#include <memory>
#include <utility>

namespace vw::frame_times {
namespace {

/// What these methods return belongs to the caller, so it is passed on without counting.
using MakeDrawing = void* (*)(id, SEL, MTLRenderPipelineDescriptor*, NSError**);
using MakeKernel = void* (*)(id, SEL, id<MTLFunction>, NSError**);

}  // namespace

PipelineBook& PipelineBook::open(id<MTLDevice> device, id<MTLLibrary> library) {
    static std::unique_ptr<PipelineBook> book;
    if (book != nullptr) {
        return *book;
    }
    book.reset(new PipelineBook(device, library));
    auto* const pages = book.get();

    const SEL drawing = @selector(newRenderPipelineStateWithDescriptor:error:);
    Method method = class_getInstanceMethod(object_getClass(device), drawing);
    const auto make_drawing = reinterpret_cast<MakeDrawing>(method_getImplementation(method));
    method_setImplementation(method, imp_implementationWithBlock(^void*(
        id self, MTLRenderPipelineDescriptor* from, NSError** error) {
        void* made = make_drawing(self, drawing, from, error);
        if (made != nullptr && !pages->is_own_) {
            pages->add((__bridge id<MTLRenderPipelineState>)made, from);
        }
        return made;
    }));

    const SEL kernel = @selector(newComputePipelineStateWithFunction:error:);
    method = class_getInstanceMethod(object_getClass(device), kernel);
    const auto make_kernel = reinterpret_cast<MakeKernel>(method_getImplementation(method));
    method_setImplementation(method, imp_implementationWithBlock(^void*(id self, id<MTLFunction> from, NSError** error) {
        void* made = make_kernel(self, kernel, from, error);
        if (made != nullptr) {
            pages->add((__bridge id<MTLComputePipelineState>)made, from);
        }
        return made;
    }));
    return *book;
}

const PipelineBook::Entry* PipelineBook::find(id pipeline) const {
    NSString* name = [names_ objectForKey:pipeline];
    return name == nil ? nullptr : &entries_.at(name.UTF8String);
}

std::vector<const PipelineBook::Entry*> PipelineBook::all() const {
    std::vector<const Entry*> all;
    for (const auto& [name, entry] : entries_) {
        all.push_back(&entry);
    }
    return all;
}

void PipelineBook::add(id<MTLRenderPipelineState> made, MTLRenderPipelineDescriptor* from) {
    Entry entry{.drawing = [from copy]};
    entry.name = std::string{from.vertexFunction.name.UTF8String} + " > " + from.fragmentFunction.name.UTF8String;
    if (entry.is_transparent()) {
        entry.name += " (see-through)";
    }
    [names_ setObject:@(entry.name.c_str()) forKey:made];
    if (entries_.contains(entry.name)) {
        return;
    }
    if (from.colorAttachments[0].pixelFormat == MTLPixelFormatR8Uint) {
        // Numbers of places that can be looked at. They cannot be added up, and nobody sees them.
        entries_.emplace(entry.name, std::move(entry));
        return;
    }
    id<MTLFunction> even =
        [library_ newFunctionWithName:entry.is_transparent() ? @"painted_glass_fragment" : @"painted_fragment"];
    MTLRenderPipelineDescriptor* changed = [from copy];
    changed.fragmentFunction = even;
    entry.painted = make(changed);
    changed = [from copy];
    MTLRenderPipelineColorAttachmentDescriptor* color = changed.colorAttachments[0];
    color.blendingEnabled = YES;
    color.sourceRGBBlendFactor = color.sourceAlphaBlendFactor = MTLBlendFactorOne;
    color.destinationRGBBlendFactor = color.destinationAlphaBlendFactor = MTLBlendFactorOne;
    entry.added = make(changed);
    changed.fragmentFunction = even;
    entry.added_even = make(changed);
    entries_.emplace(entry.name, std::move(entry));
}

void PipelineBook::add(id<MTLComputePipelineState> made, id<MTLFunction> from) {
    [names_ setObject:from.name forKey:made];
    entries_.try_emplace(from.name.UTF8String, Entry{.name = from.name.UTF8String, .function = from});
}

/// Nil where it cannot be done, as for a picture of whole numbers.
id<MTLRenderPipelineState> PipelineBook::make(MTLRenderPipelineDescriptor* from) const {
    auto& is_own = const_cast<PipelineBook*>(this)->is_own_;
    is_own = true;
    id<MTLRenderPipelineState> made = [device_ newRenderPipelineStateWithDescriptor:from error:nil];
    is_own = false;
    return made;
}

}  // namespace vw::frame_times
