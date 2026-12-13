#include <VWScreen/Measure/PicturesCheck.hpp>

#include <VWClient/Render/PictureLibrary.hpp>

#include <algorithm>
#include <bit>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

namespace vw::measure {
namespace {

using client::PictureLibrary;

constexpr NSUInteger kSide = 1024;
/// With all smaller sizes, and some room as chips keep pictures in whole blocks.
constexpr auto kPictureBytes = kSide * kSide / 4 * 3 / 2;

bool holds(bool is_right, const char* rule) {
    std::printf("%s  %s\n", is_right ? "right" : "WRONG", rule);
    return is_right;
}

id<MTLTexture> picture(id<MTLDevice> device) {
    MTLTextureDescriptor* descriptor = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatASTC_8x8_sRGB
                                                                                          width:kSide
                                                                                         height:kSide
                                                                                      mipmapped:YES];
    descriptor.mipmapLevelCount = std::bit_width(kSide);
    return [device newTextureWithDescriptor:descriptor];
}

}  // namespace

int PicturesCheck::run(id<MTLDevice> device) {
    PictureLibrary library{device, {.folder = nil, .largest = kSide}};
    const auto name = [](int number) { return "picture-" + std::to_string(number); };
    const auto put = [&](int first, int last) {
        for (int i = first; i < last; ++i) @autoreleasepool {
            static_cast<void>(library.add(name(i), picture(device)));
        }
        @autoreleasepool {
            library.publish();
        }
    };
    const auto take = [&](int first, int last) {
        @autoreleasepool {
            for (int i = first; i < last; ++i) {
                library.remove(name(i));
            }
            library.publish();
        }
        // The chip gives memory back a moment later.
        std::this_thread::sleep_for(std::chrono::seconds{2});
    };
    const auto before = device.currentAllocatedSize;
    const auto more = [&] { return device.currentAllocatedSize - std::min(before, device.currentAllocatedSize); };
    put(0, 100);
    const auto full = more();
    bool is_right = holds(full > 0 && full < 100 * kPictureBytes, "A hundred pictures take the room of a hundred");
    take(10, 100);
    is_right &= holds(more() < full / 4, "Ten that are left take the room of some more than ten");
    is_right &= holds(library.find(name(9)).layer == 9, "Those that stay do not change their places");
    put(100, 102);
    is_right &= holds(library.find(name(101)).layer == 11, "New ones take the free places");
    static_cast<void>(library.add(name(200), picture(device)));
    library.remove(name(200));
    library.publish();
    is_right &= holds(library.find(name(200)).shelf == VWPeopleNoPicture, "One that goes before it was shown does no harm");
    take(0, 102);
    is_right &= holds(more() < full / 50, "An empty library takes nothing");
    return is_right ? EXIT_SUCCESS : EXIT_FAILURE;
}

}  // namespace vw::measure
