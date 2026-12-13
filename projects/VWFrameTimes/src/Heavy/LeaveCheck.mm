#include <VWFrameTimes/Heavy/LeaveCheck.hpp>

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Models/ImportedSkins.hpp>
#include <VWClient/Performance/EyeTargets.hpp>
#include <VWClient/Performance/RouteView.hpp>
#include <VWClient/Render/PeoplePass.hpp>
#include <VWClient/Render/SkinWorkshop.hpp>
#include <VWClientCore/Body/BodyMath.hpp>
#include <VWFrameTimes/Heavy/ServedFiles.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <span>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace vw::frame_times {
namespace {

using Look = std::shared_ptr<const avatar::AvatarLook>;
using Pixels = std::vector<std::uint8_t>;

constexpr client::EyeTargets::Size kSize{600, 600};
constexpr float kMetresAway = 1.5F;
constexpr int kMostPictures = 2'000;
/// Until nobody changes softly from one version to the next any more.
constexpr int kSettled = 60;

Look look_of(const std::string& person) {
    auto look = std::make_shared<avatar::AvatarLook>();
    static_cast<void>(look->set_person(person));
    return look;
}

class Stage {
public:
    Stage(id<MTLDevice> device, id<MTLLibrary> library, NSURL* people)
        : queue_([device newCommandQueue]),
          factory_(device, library, client::EyeTargets::formats()),
          targets_(device, kSize),
          memory_(device),
          pass_(factory_, device, {.folder = people, .brings_everybody = false}) {
        while (!pass_.has_looked()) {
            std::this_thread::sleep_for(std::chrono::milliseconds{5});
        }
        if (pass_.is_ready()) {
            workshop_ = std::make_unique<client::SkinWorkshop>(device, library, pass_.shelf(), people);
        }
    }

    [[nodiscard]] const client::PeoplePass& pass() const { return pass_; }
    /// A skin in one color.
    [[nodiscard]] Look paint(const Look& look) {
        auto painted = std::make_shared<avatar::AvatarLook>(*look);
        painted->set_painted_skin(files_.add_skin(0x40'70'C0U));
        return painted;
    }

    /// One picture of somebody in the middle.
    Pixels draw(const Look& look, bool is_wanted) {
        Pixels pixels;
        @autoreleasepool {
            static_cast<void>(files_.serve(*link_));
            client::PlacedAvatar person{
                .avatar = {.position = {0, 0, -kMetresAway}, .yaw = client::body::kPi, .scale = 1.0F},
                .metres = kMetresAway,
                .player = PlayerId{7},
                .look = look};
            person.skin = workshop_->skin_of(person.player, look, skins_);
            has_skin_ = person.skin != nullptr;
            workshop_->end_frame();
            const auto scene = client::RouteView::uniforms({"leaving", 0, 0, 0, -8, 0, false}, client::FrameParts::all(), kSize);
            id<MTLCommandBuffer> commands = [queue_ commandBuffer];
            memory_.begin_frame(commands);
            pass_.advance(std::span{&person, 1}, ground_, scene.views[0].eye_position, client::ViewBounds{scene.views}, 1.0);
            pass_.prepare(commands, scene, memory_);
            id<MTLRenderCommandEncoder> encoder = targets_.begin(commands, scene);
            pass_.encode(encoder, false);
            [encoder endEncoding];
            [commands commit];
            if (is_wanted) {
                pixels = targets_.read(queue_);
            }
        }
        return pixels;
    }

    /// The picture when all of them is there. Empty when they never come.
    Pixels settled(const Look& look) {
        int calm = 0;
        for (int i = 0; i < kMostPictures; ++i) {
            static_cast<void>(draw(look, false));
            const bool is_there = !pass_.shelf().is_waiting_for(*look) && has_skin_ == look->painted_skin().has_value();
            calm = is_there ? calm + 1 : 0;
            if (calm == kSettled) {
                return draw(look, true);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{2});
        }
        return {};
    }

private:
    id<MTLCommandQueue> queue_;
    client::PipelineFactory factory_;
    client::EyeTargets targets_;
    client::FrameMemory memory_;
    client::PeoplePass pass_;
    client::WorldGround ground_;
    ServedFiles files_;
    std::shared_ptr<client::FileLink> link_ = std::make_shared<client::FileLink>();
    std::shared_ptr<client::ImportedSkins> skins_ = std::make_shared<client::ImportedSkins>(link_);
    std::unique_ptr<client::SkinWorkshop> workshop_;
    bool has_skin_ = false;
};

std::size_t different(const Pixels& one, const Pixels& other) {
    constexpr int kAllowed = 2;
    std::size_t count = 0;
    for (std::size_t i = 0; i < std::min(one.size(), other.size()); ++i) {
        count += std::abs(int{one[i]} - int{other[i]}) > kAllowed ? 1 : 0;
    }
    return count;
}

}  // namespace

LeaveCheck::Verdict LeaveCheck::run() const {
    Stage stage{device_, library_, people_};
    if (!stage.pass().is_ready() || stage.pass().notes()->size() < 2) {
        std::printf("There are not enough people.\n");
        return Verdict::NoPeople;
    }
    const auto& notes = *stage.pass().notes();
    const auto other = look_of(notes[0].name);
    const auto plain = look_of(notes[1].name);
    bool is_good = true;
    auto now = std::chrono::steady_clock::now();
    for (const auto& [look, words] : {std::pair{plain, "as they came"}, std::pair{stage.paint(plain), "in a painted skin"}}) {
        const auto before = stage.settled(look);
        const auto alone = stage.settled(other);
        // Others are drawn while the model goes.
        for (int i = 0; i < 4; ++i) {
            now += 2 * client::LastUse::kKept;
            stage.pass().shelf().tidy(now);
            static_cast<void>(stage.draw(other, false));
        }
        const bool has_gone = stage.pass().shelf().is_waiting_for(*look);
        const auto between = stage.draw(look, true);
        const auto after = stage.settled(look);
        const auto wrong = different(before, after);
        const bool is_right = has_gone && !before.empty() && !after.empty() && !between.empty() && wrong == 0 &&
                              different(before, alone) > 0;
        std::printf("%s: %s, %zu of %zu values are different after they came back\n", words,
                    has_gone ? "the model went" : "the model STAYED", wrong, before.size());
        is_good = is_good && is_right;
    }
    return is_good ? Verdict::Good : Verdict::Bad;
}

}  // namespace vw::frame_times
