#include <VWScreen/Measure/MetalList.hpp>

#import <objc/runtime.h>

#include <algorithm>
#include <format>
#include <map>
#include <mutex>
#include <vector>

namespace vw::measure {
namespace {

std::mutex& gate() {
    static std::mutex mutex;
    return mutex;
}

/// Holds nobody back from going.
NSHashTable* made() {
    static NSHashTable* const all = [NSHashTable hashTableWithOptions:NSPointerFunctionsWeakMemory |
                                                                      NSPointerFunctionsObjectPointerPersonality];
    return all;
}

id note(id resource) {
    if (resource != nil) {
        const std::scoped_lock lock{gate()};
        [made() addObject:resource];
    }
    return resource;
}

/// The method as the device has it, and what is put in its place.
IMP usual(Method method) {
    return method_getImplementation(method);
}

void replace(Class kind, SEL name, id (^make)(IMP)) {
    if (Method method = class_getInstanceMethod(kind, name)) {
        method_setImplementation(method, imp_implementationWithBlock(make(usual(method))));
    }
}

std::string name_of(id<MTLResource> resource) {
    if (resource.label.length > 0) {
        return resource.label.UTF8String;
    }
    if ([resource conformsToProtocol:@protocol(MTLTexture)]) {
        const auto picture = static_cast<id<MTLTexture>>(resource);
        return std::format("(picture {} x {} x {}, format {})", picture.width, picture.height,
                           std::max(picture.arrayLength, picture.depth), static_cast<int>(picture.pixelFormat));
    }
    return "(buffer)";
}

struct Sum {
    std::string name;
    std::size_t count = 0;
    double bytes = 0.0;
};

}  // namespace

void MetalList::begin(id<MTLDevice> device) {
    Class kind = object_getClass(device);
    replace(kind, @selector(newTextureWithDescriptor:), ^(IMP from) {
      const auto call = reinterpret_cast<id (*)(id, SEL, id)>(from);
      return ^id(id self, id descriptor) { return note(call(self, @selector(newTextureWithDescriptor:), descriptor)); };
    });
    replace(kind, @selector(newBufferWithLength:options:), ^(IMP from) {
      const auto call = reinterpret_cast<id (*)(id, SEL, NSUInteger, NSUInteger)>(from);
      return ^id(id self, NSUInteger length, NSUInteger options) {
        return note(call(self, @selector(newBufferWithLength:options:), length, options));
      };
    });
    replace(kind, @selector(newBufferWithBytes:length:options:), ^(IMP from) {
      const auto call = reinterpret_cast<id (*)(id, SEL, const void*, NSUInteger, NSUInteger)>(from);
      return ^id(id self, const void* bytes, NSUInteger length, NSUInteger options) {
        return note(call(self, @selector(newBufferWithBytes:length:options:), bytes, length, options));
      };
    });
}

std::string MetalList::in_words(id<MTLDevice> device) {
    constexpr double kMegabyte = 1e6;
    std::map<std::string, Sum> sums;
    double known = 0.0;
    {
        const std::scoped_lock lock{gate()};
        for (id<MTLResource> resource in made()) {
            const auto name = name_of(resource);
            auto& sum = sums[name];
            sum.name = name;
            ++sum.count;
            const auto bytes = static_cast<double>(resource.allocatedSize);
            sum.bytes += bytes;
            known += bytes;
        }
    }
    std::vector<Sum> order;
    std::ranges::transform(sums, std::back_inserter(order), [](const auto& entry) { return entry.second; });
    std::ranges::sort(order, std::greater{}, &Sum::bytes);
    std::string table;
    for (const auto& [name, count, bytes] : order) {
        table += std::format("{:9.2f} MB {:5}  {}\n", bytes / kMegabyte, count, name);
    }
    const auto all = static_cast<double>(device.currentAllocatedSize);
    return table + std::format("{:9.2f} MB        made by Metal itself\n{:9.2f} MB        all\n",
                               (all - known) / kMegabyte, all / kMegabyte);
}

}  // namespace vw::measure
