#include <VWFrameTimes/Heavy/SkinCheck.hpp>

#include <VWBot/Crowd/Showcase.hpp>
#include <VWClient/Models/ImportedSkins.hpp>
#include <VWClient/Render/PeopleShelf.hpp>
#include <VWClient/Render/SkinWorkshop.hpp>
#include <VWFrameTimes/Heavy/ServedFiles.hpp>

#include <chrono>
#include <cstdio>
#include <memory>
#include <thread>
#include <vector>

namespace vw::frame_times {

SkinCheck::Verdict SkinCheck::run() const {
    // Their skins wait for each other, so all but the first are fitted later than they were asked for.
    constexpr std::uint32_t kPeople = 12;
    constexpr auto kPause = std::chrono::milliseconds{5};
    constexpr int kMostPauses = 6'000;

    const client::PeopleShelf shelf{device_, library_, {.folder = people_}};
    while (!shelf.has_finished()) {
        std::this_thread::sleep_for(kPause);
    }
    if (shelf.models().empty()) {
        std::printf("There are no people to dress.\n");
        return Verdict::NoPeople;
    }
    ServedFiles files;
    std::vector<std::shared_ptr<const avatar::AvatarLook>> looks;
    for (std::uint32_t i = 0; i < kPeople; ++i) {
        auto look = bot::Showcase::look(i).value();
        look.set_painted_skin(files.add_skin(0x80'50'30U + i * 0x02'03'04U));
        looks.push_back(std::make_shared<const avatar::AvatarLook>(look));
    }
    const auto link = std::make_shared<client::FileLink>();
    const auto skins = std::make_shared<client::ImportedSkins>(link);
    client::SkinWorkshop workshop{device_, library_, shelf, people_};
    std::size_t dressed = 0;
    for (int i = 0; i < kMostPauses && dressed < looks.size(); ++i) {
        static_cast<void>(files.serve(*link));
        dressed = 0;
        workshop.follow(shelf);
        for (std::uint32_t k = 0; k < looks.size(); ++k) {
            // As in a picture, whose own list is gone when it is done.
            auto of_picture = skins;
            dressed += workshop.skin_of(PlayerId{k + 1}, looks[k], of_picture) != nullptr ? 1 : 0;
            of_picture = nullptr;
        }
        workshop.end_frame();
        std::this_thread::sleep_for(kPause);
    }
    std::printf("%zu of %zu people wear the skin that they painted\n", dressed, looks.size());
    return dressed == looks.size() ? Verdict::Good : Verdict::Bad;
}

}  // namespace vw::frame_times
