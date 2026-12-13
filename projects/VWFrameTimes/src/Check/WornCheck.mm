#include <VWFrameTimes/Check/WornCheck.hpp>

#include <VWFrameTimes/Check/GlassesPlay.hpp>
#include <VWFrameTimes/Check/StandInGlasses.hpp>

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Performance/RouteView.hpp>
#include <VWClient/Render/BodyWorkshop.hpp>
#include <VWClient/Render/Upload.hpp>
#include <VWClientCore/Look/ClothesSet.hpp>

#include <chrono>
#include <cstdio>
#include <string>
#include <thread>

namespace vw::frame_times {

using avatar::AvatarLook;
using avatar::LookItemId;
using avatar::LookSlot;
using client::PersonBody;
using client::PersonFile;

namespace {

constexpr LookItemId kGlasses{4'000'000'000};
constexpr PlayerId kSomebody{7};
constexpr auto kPause = std::chrono::milliseconds{5};
constexpr float kMetresAway = 0.9F;

struct Kind {
    const char* name;
    const char* person;
    LookItemId clothes;
    float head;
};
constexpr std::array kKinds{Kind{"as made", "ada", {}, 0.0F}, Kind{"large head", "ben", {}, 1.0F},
                            Kind{"beach clothes", "hugo", client::kClothesSets[0].number, 0.0F}};

std::shared_ptr<const AvatarLook> look_of(const Kind& kind, bool has_glasses) {
    auto look = std::make_shared<AvatarLook>();
    look->set_person(kind.person);
    look->set_slider(avatar::LookSlider::HeadSize, kind.head);
    look->wear(LookSlot::Outfit, {.id = kind.clothes});
    if (has_glasses) {
        look->wear(LookSlot::Glasses, {.id = kGlasses});
    }
    return look;
}

/// Waits until the workshop has made it. Null for who needs none. Each time for somebody new, as
/// the others keep their last body until then.
std::shared_ptr<const PersonBody> body_of(client::BodyWorkshop& workshop, PlayerId player,
                                          const std::shared_ptr<const AvatarLook>& look) {
    constexpr int kMostPauses = 1000;
    for (int i = 0; i < kMostPauses; ++i) {
        if (auto body = workshop.body_of(player, look)) {
            return body;
        }
        if (!look->has_sliders() && look->item(LookSlot::Glasses).id == LookItemId{}) {
            return nullptr;
        }
        std::this_thread::sleep_for(kPause);
    }
    return nullptr;
}

/// The glasses of that body without the person.
std::shared_ptr<const PersonBody> only_glasses(id<MTLDevice> device, const PersonFile& person, const PersonBody& body) {
    const auto glasses = stand_in_glasses();
    const std::array things{&glasses.mesh};
    auto joined = client::JoinedBody::join(person, person.points(), person.low(), person.size(), things);
    for (std::size_t i = 0; i < joined.levels.size(); ++i) {
        const auto leave_out = [](PersonFile::Range& range, const PersonFile::Range& own) {
            range.first += own.count;
            range.count -= own.count;
        };
        leave_out(joined.levels[i].solid, person.levels()[i].solid);
        leave_out(joined.levels[i].cut, person.levels()[i].cut);
        leave_out(joined.levels[i].soft, person.levels()[i].soft);
    }
    const client::WornThings worn{.person_points = person.points().size(),
                                  .levels = joined.levels,
                                  .indices = client::upload(device, joined.indices),
                                  .surfaces = glasses.surfaces,
                                  .places = joined.places,
                                  .usual = body.worn()->usual};
    return std::make_shared<const PersonBody>(device, body.shape(), person.low(), person.size(), person.move_size(),
                                              joined.points, std::make_shared<const client::WornThings>(worn));
}

/// Somebody who does the play, drawn in one of two ways.
class Stage {
public:
    Stage(const client::PipelineFactory& factory, id<MTLDevice> device, NSURL* people)
        : pass_(factory, device, {.folder = people}), memory_(device) {
        while (!pass_.has_looked()) {
            std::this_thread::sleep_for(kPause);
        }
    }

    [[nodiscard]] bool is_ready() const { return pass_.is_ready(); }
    void dress(std::shared_ptr<const AvatarLook> look, std::shared_ptr<const PersonBody> body) {
        person_ = {.avatar = {.position = {0, 0, -kMetresAway}, .yaw = client::body::kPi + 0.35F, .scale = 1.0F},
                   .metres = kMetresAway,
                   .player = kSomebody,
                   .look = std::move(look),
                   .body = std::move(body)};
    }

    void prepare(id<MTLCommandBuffer> commands, const GlassesPlay& play, double moment, const VWSceneUniforms& scene,
                 const client::WorldGround& ground) {
        memory_.begin_frame(commands);
        play.pose(person_, moment);
        pass_.advance(std::span{&person_, 1}, ground, scene.views[0].eye_position, client::ViewBounds{scene.views},
                      start_ + moment);
        pass_.prepare(commands, scene, memory_, true);
    }
    /// For the next play.
    void rest() { start_ += GlassesPlay::kSeconds + 1.0; }

    [[nodiscard]] const client::PeoplePass& pass() const { return pass_; }

private:
    client::PeoplePass pass_;
    client::FrameMemory memory_;
    client::PlacedAvatar person_{};
    double start_ = 0.0;
};

struct Difference {
    std::size_t seen = 0;
    std::size_t wrong = 0;
};

void compare(const std::vector<std::uint8_t>& one, const std::vector<std::uint8_t>& other, Difference& found) {
    constexpr std::size_t kBytesPerPixel = 4;
    constexpr int kAllowed = 8;
    for (std::size_t i = 0; i < one.size(); i += kBytesPerPixel) {
        bool is_wrong = false;
        for (std::size_t k = i; k < i + 3; ++k) {
            is_wrong = is_wrong || std::abs(int{one[k]} - int{other[k]}) > kAllowed;
        }
        ++found.seen;
        found.wrong += is_wrong ? 1 : 0;
    }
}

}  // namespace

WornCheck::WornCheck(id<MTLDevice> device, id<MTLLibrary> library, NSURL* people, client::EyeTargets::Size size)
    : device_(device),
      queue_([device newCommandQueue]),
      factory_(device, library, client::EyeTargets::formats()),
      targets_(device, size),
      people_(people),
      size_(size) {}

WornCheck::Verdict WornCheck::run(NSURL* pictures) const {
    constexpr int kFrames = 180;
    constexpr int kFramesPerPicture = 15;
    /// Single pixels where two edges meet.
    constexpr double kMostWrong = 0.0001;
    Stage joined{factory_, device_, people_};
    Stage bare{factory_, device_, people_};
    Stage glasses{factory_, device_, people_};
    if (!joined.is_ready()) {
        std::printf("There are no people to draw.\n");
        return Verdict::NoPeople;
    }
    client::BodyWorkshop workshop{device_, people_};
    workshop.wearables().add(LookSlot::Glasses, kGlasses, std::make_shared<const client::WearableThing>(stand_in_glasses()));
    const client::WorldGround ground;
    const auto scene = client::RouteView::uniforms({"glasses", 0, 0, 0, -8, 0, false}, client::FrameParts::all(), size_);
    bool is_good = true;
    std::uint64_t customers = 0;
    for (const auto& kind : kKinds) {
        NSString* name = @(kind.clothes == LookItemId{} ? kind.person
                                                        : client::kClothesSets[0].file_name(kind.person).c_str());
        NSData* bytes = [NSData dataWithContentsOfURL:[[people_ URLByAppendingPathComponent:name]
                                                          URLByAppendingPathExtension:@"vwperson"]];
        const auto person = PersonFile::read({static_cast<const std::byte*>(bytes.bytes), bytes.length});
        if (!person) {
            std::printf("%-14s is not in this folder\n", kind.name);
            continue;
        }
        const auto look = look_of(kind, true);
        const auto whole = body_of(workshop, PlayerId{++customers}, look);
        const auto plain = look_of(kind, false);
        if (whole == nullptr || whole->worn() == nullptr) {
            std::printf("%-14s did not get a body with glasses\n", kind.name);
            is_good = false;
            continue;
        }
        joined.dress(look, whole);
        bare.dress(plain, body_of(workshop, PlayerId{++customers}, plain));
        glasses.dress(plain, only_glasses(device_, *person, *whole));
        GlassesPlay play;
        Difference found;
        for (int frame = 0; frame < kFrames; ++frame) {
            const auto moment = GlassesPlay::kSeconds * frame / kFrames;
            const bool is_kept = frame % kFramesPerPicture == 0 && frame > 0;
            const auto show = [&](std::span<Stage* const> stages, const char* way) {
                id<MTLCommandBuffer> commands = [queue_ commandBuffer];
                for (auto* stage : stages) {
                    stage->prepare(commands, play, moment, scene, ground);
                }
                std::vector<std::uint8_t> pixels;
                if (is_kept) {
                    id<MTLRenderCommandEncoder> encoder = targets_.begin(commands, scene);
                    for (auto* stage : stages) {
                        stage->pass().encode(encoder, false);
                    }
                    [encoder endEncoding];
                }
                [commands commit];
                if (is_kept) {
                    pixels = targets_.read(queue_);
                    if (pictures != nil) {
                        targets_.save(queue_, [pictures URLByAppendingPathComponent:
                                                            [NSString stringWithFormat:@"%@-%03d-%s.png", name, frame, way]]);
                    }
                }
                return pixels;
            };
            const auto one = show(std::array{&joined}, "joined");
            const auto other = show(std::array{&bare, &glasses}, "apart");
            compare(one, other, found);
            play.watch(joined.pass(), kSomebody, moment);
        }
        for (auto* stage : {&joined, &bare, &glasses}) {
            stage->rest();
        }
        std::printf("%-14s %zu of %zu pixels are different\n", kind.name, found.wrong, found.seen);
        is_good = is_good && found.seen > 0 &&
                  static_cast<double>(found.wrong) < kMostWrong * static_cast<double>(found.seen);
    }
    return is_good ? Verdict::Good : Verdict::Different;
}

}  // namespace vw::frame_times
