#include <VWFrameTimes/Moving/MovingWork.hpp>

#include <VWClient/App/Visit.hpp>
#include <VWClient/Performance/RouteTown.hpp>
#include <VWClient/Play/WorldPlay.hpp>
#include <VWClient/Render/WorldPasses.hpp>
#include <VWClient/View/ScreenPicture.hpp>
#include <VWClientCore/Timing/FrameTally.hpp>
#include <VWFrameTimes/Moving/StandInBody.hpp>
#include <VWFrameTimes/Moving/StandInNews.hpp>

#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <format>
#include <stdexcept>
#include <thread>
#include <vector>

/// In the system's library, but in no header of it.
extern "C" int thread_selfcounts(int kind, void* counts, std::size_t size);

namespace vw::frame_times {
namespace {

using client::WorldPlay;

constexpr float kFrameSeconds = 1.0F / 90.0F;

/// All that this thread has carried out so far.
std::uint64_t instructions() {
    constexpr int kInstructionsAndCycles = 1;
    std::array<std::uint64_t, 2> counts{};
    if (thread_selfcounts(kInstructionsAndCycles, counts.data(), sizeof(counts)) != 0) {
        throw std::runtime_error("This Mac does not count instructions.");
    }
    return counts.front();
}

/// A visit without a server, on the land that the app makes by itself.
class Stay {
public:
    Stay(id<MTLDevice> device, id<MTLLibrary> library)
        : visit_(make_visit()),
          options_(client::OptionsHelper::make(visit_->travels, visit_->friends, visit_->chat, visit_->rights, {})),
          connection_(visit_->door, "Counted", visit_->report, visit_->travels, visit_->friends, visit_->chat,
                      visit_->looks, visit_->inventory, visit_->rights, visit_->files, visit_->away,
                      visit_->companion_wish),
          pipelines_(device, library, client::ScreenPicture::kFormats),
          passes_(pipelines_, device, *visit_->sign, options_->link()),
          play_(body_, visit_->hands, *visit_->eye_level, connection_, visit_->land->land(), menu_, options_->link(),
                *visit_->previews, device) {
        // The land comes from another thread.
        constexpr int kLongestWait = 3000;
        for (int i = 0; play_.moment().ground.server_land() == nullptr; ++i) {
            if (i == kLongestWait) {
                throw std::runtime_error("The land never came.");
            }
            step();
            std::this_thread::sleep_for(std::chrono::milliseconds{10});
        }
    }

    void build_town() {
        constexpr float kSeenMetres = 256.0F;
        const auto scene = play_.moment().scene;
        const auto& ground = play_.moment().ground;
        const auto town = client::RouteTown::around(
            scene, [&](float x, float z) { return ground.at(x, z).height; }, 0.0F, 0.0F, kSeenMetres);
        StandInNews news{town};
        connection_.things_link().run(news);
    }

    /// The middle of a second.
    [[nodiscard]] double count(bool is_walking) {
        // Until then all things stand, and the player walks evenly.
        constexpr int kBefore = 600;
        constexpr int kCounted = 90;
        body_.set_walking(is_walking);
        std::vector<double> counts;
        for (int i = 0; i < kBefore + kCounted; ++i) {
            const auto before = instructions();
            step();
            if (i >= kBefore) {
                counts.push_back(static_cast<double>(instructions() - before));
            }
        }
        return client::FrameTally::percentile(counts, 0.5);
    }

private:
    static std::unique_ptr<client::Visit> make_visit() {
        auto visit = std::make_unique<client::Visit>();
        visit->chat = std::make_shared<client::ChatLink>();
        visit->looks = std::make_shared<client::LookLink>();
        visit->files = std::make_shared<client::FileLink>();
        visit->away = std::make_shared<client::AwayLink>();
        visit->land = std::make_shared<const client::LandAhead>();
        return visit;
    }

    void step() {
        @autoreleasepool {
            play_.advance(kFrameSeconds, passes_);
        }
    }

    std::unique_ptr<client::Visit> visit_;
    client::MenuLink menu_;
    std::shared_ptr<client::OptionsHelper> options_;
    client::WorldConnection connection_;
    client::PipelineFactory pipelines_;
    client::WorldPasses passes_;
    StandInBody body_;
    WorldPlay<StandInBody> play_;
};

}  // namespace

std::string MovingWork::run() const {
    const auto stay = std::make_unique<Stay>(device_, library_);
    std::string table = "view,instructions\n";
    const auto add = [&](const char* name, bool is_walking) {
        table += std::format("{},{:.0f}\n", name, stay->count(is_walking));
    };
    add("standing", false);
    add("walking", true);
    stay->build_town();
    add("standing in a town", false);
    add("walking in a town", true);
    return table;
}

}  // namespace vw::frame_times
