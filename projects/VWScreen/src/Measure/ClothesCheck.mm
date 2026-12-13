#include <VWScreen/Measure/ClothesCheck.hpp>

#include <VWClient/Render/PeopleShelf.hpp>
#include <VWClientCore/Look/ClothesSet.hpp>
#include <VWClientCore/Look/Wardrobe.hpp>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

namespace vw::measure {
namespace {

using client::PeopleShelf;
using client::Wardrobe;

constexpr PlayerId kSomebody{7};

bool holds(bool is_right, const char* rule) {
    std::printf("%s  %s\n", is_right ? "right" : "WRONG", rule);
    return is_right;
}

/// False when it takes too long.
bool wait_for(const auto& condition) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds{60};
    while (!condition()) {
        if (std::chrono::steady_clock::now() > end) {
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{5});
    }
    return true;
}

/// `dressed` was worn just now.
bool check_leaving(id<MTLDevice> device, const PeopleShelf& shelf, const avatar::AvatarLook& dressed) {
    const auto now = std::chrono::steady_clock::now();
    const auto full = device.currentAllocatedSize;
    const auto tidy_twice = [&](TimePoint at) {
        shelf.tidy(at);
        shelf.tidy(at);
    };
    tidy_twice(now);
    static_cast<void>(shelf.model_of(kSomebody, &dressed));
    tidy_twice(now + client::LastUse::kKept - std::chrono::seconds{1});
    tidy_twice(now + client::LastUse::kKept + std::chrono::seconds{1});
    std::this_thread::sleep_for(std::chrono::seconds{1});
    bool is_right = holds(!shelf.is_waiting_for(dressed), "Clothes stay while somebody wears them now and then");
    tidy_twice(now + 2 * client::LastUse::kKept + std::chrono::seconds{1});
    is_right &= holds(wait_for([&] { return shelf.is_waiting_for(dressed); }), "They go when nobody wears them");
    is_right &= holds(wait_for([&] { return device.currentAllocatedSize < full; }), "Their memory is free again");
    static_cast<void>(shelf.model_of(kSomebody, &dressed));
    is_right &= holds(wait_for([&] { return !shelf.is_waiting_for(dressed); }), "And they come back");
    return is_right;
}

}  // namespace

int ClothesCheck::run(id<MTLDevice> device, id<MTLLibrary> shaders, NSURL* people) {
    const PeopleShelf shelf{device, shaders, {.folder = people, .brings_all_clothes = false}};
    if (!wait_for([&] { return shelf.has_finished(); }) || shelf.is_empty()) {
        std::puts("No people here");
        return kSkipped;
    }
    const Wardrobe wardrobe{shelf.notes()};
    const auto plain = Wardrobe::with_person({}, wardrobe.people().front().name);
    const auto offered = wardrobe.clothes(plain);
    if (offered.size() < 2) {
        std::puts("Nobody here has other clothes");
        return kSkipped;
    }
    const auto dressed = Wardrobe::with_clothes(plain, offered.back().number);
    const auto unknown = Wardrobe::with_clothes(plain, avatar::LookItemId{999});
    const auto* own = &shelf.model_of(kSomebody, &plain);
    bool is_right = holds(!wardrobe.colors(dressed).empty(), "Colors of clothes are known before anybody wears them");
    is_right &= holds(&shelf.model_of(kSomebody, &unknown) == own && !shelf.is_waiting_for(unknown),
                      "Clothes that this app does not know are not waited for");
    is_right &= holds(!shelf.has_read_clothes() && shelf.is_waiting_for(dressed), "Nothing is read that nobody wears");
    const auto asked = std::chrono::steady_clock::now();
    is_right &= holds(&shelf.model_of(kSomebody, &dressed) == own, "Until they are there, people wear their own");
    is_right &= holds(wait_for([&] { return !shelf.is_waiting_for(dressed); }), "They come when somebody wears them");
    std::printf("       after %.0f ms\n",
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - asked).count());
    const auto* worn = &shelf.model_of(kSomebody, &dressed);
    is_right &= holds(worn != own && shelf.has_read_clothes(), "Then they are shown");
    is_right &= holds(&shelf.model_of(kSomebody, &plain) == own, "Others keep their own");
    const PeopleShelf again{device, shaders, {.folder = people, .brings_all_clothes = false}};
    is_right &= holds(again == shelf && &again.model_of(kSomebody, &dressed) == worn, "Nobody reads the same people twice");
    is_right &= check_leaving(device, shelf, dressed);
    return is_right ? EXIT_SUCCESS : EXIT_FAILURE;
}

}  // namespace vw::measure
