#include "Bench.hpp"
#include "BenchChip.hpp"

#include <VWPhysics/World/PhysicsWorld.hpp>

#include <cstdlib>
#include <span>

namespace vw::bench {
namespace {

using namespace vw::physics;

class Gravity : public IGravity<Gravity> {
public:
    static constexpr PartId kId{10};

private:
    friend class IGravity<Gravity>;
    [[nodiscard]] globe::Vector do_pull_at(const globe::Vector& from_centre) const {
        return globe::Ball::gravity_at(from_centre);
    }
};

class Hills : public IGround<Hills> {
public:
    static constexpr PartId kId{20};
    explicit Hills(bool is_level) : is_level_(is_level) {}

private:
    friend class IGround<Hills>;
    [[nodiscard]] bool do_heights(const GroundWindow& window, std::span<float> heights) const {
        for (std::uint32_t i = 0; i < GroundWindow::kCorners; ++i) {
            const auto direction =
                window.piece.direction_at(window.column + i % GroundWindow::kPoints,
                                          window.row + i / GroundWindow::kPoints);
            heights[i] = static_cast<float>(Scene::height(direction, is_level_));
        }
        return true;
    }

    bool is_level_;
};

class OwnEngine : public IBenchEngine<OwnEngine> {
public:
    static constexpr const char* kName = "VWPhysics";

    explicit OwnEngine(const Scene& scene)
        : world_(catalogue(), settings_of_world(),
                 Crew{ProcessorBackEnd{threads()},
                      BenchChip::open<BenchChip::Shared>(BenchChip::kShared),
                      BenchChip::open<BenchChip::Card>("gfx1201")},
                 Gravity{}, Hills{scene.is_level}) {
        let_help<BenchChip::Shared>();
        let_help<BenchChip::Card>();
        for (std::uint32_t i = 0; i < scene.bodies.size(); ++i) {
            const auto& body = scene.bodies[i];
            BodyKind kind;
            kind.shape = ShapeId{static_cast<std::uint16_t>(body.form)};
            kind.material = MaterialId{1};
            kind.motion = body.is_person ? Motion::Led : Motion::Free;
            const bool is_box = body.form == Form::Box;
            kind.scale = {body.size[0], body.form == Form::Ball ? body.size[0] : body.size[1],
                          is_box ? body.size[2] : body.size[0]};
            kind.kilograms = weight(body);
            const auto refusal = world_.put({.card = {BodyId{i}, {}},
                                             .made = kind,
                                             .place = body.place,
                                             .turn = turn(body),
                                             .speed = Real3::from(body.speed),
                                             .spin = {},
                                             .is_at_rest = body.is_at_rest});
            if (refusal != Refusal::None) {
                std::fprintf(stderr, "%s: %s\n", scene.name.c_str(),
                             std::string{reason(refusal)}.c_str());
                std::exit(1);
            }
        }
        for (const auto& body : scene.bodies) {
            turns_.push_back(turn(body));
        }
    }

private:
    friend class IBenchEngine<OwnEngine>;

    template <typename Chip>
    void let_help() {
        if (world_.crew().template member<LoomBackEnd<Chip>>().is_ready()) {
            world_.plan().let_help(StageId::Solver, {.from = Chip::kId, .part = 1.0F});
        }
    }
    template <typename Chip>
    void add_chip_times(std::string& words) {
        auto& chip = world_.crew().template member<LoomBackEnd<Chip>>();
        if (chip.done() + chip.missed() > 0) {
            char word[96];
            std::snprintf(word, sizeof word, "chip %.1f, %zu done, %zu missed;",
                          chip.take_milliseconds(), chip.done(), chip.missed());
            words += word;
        }
    }

    [[nodiscard]] static Settings settings_of_world() {
        const auto* parts = std::getenv("VW_PARTS");
        Settings settings;
        settings.parts_per_step = parts != nullptr ? std::atoi(parts) : settings.parts_per_step;
        settings.step_seconds = 1.0F / static_cast<float>(steps_a_second());
        settings.most_bodies = 1U << 18U;
        settings.ground = MaterialId{1};
        return settings;
    }
    [[nodiscard]] static unsigned threads() {
        const auto* wanted = std::getenv("VW_THREADS");
        return wanted != nullptr ? static_cast<unsigned>(std::atoi(wanted)) : 1U;
    }
    [[nodiscard]] static std::string do_settings() {
        return std::to_string(threads()) + " threads " + std::to_string(steps_a_second()) + "/s" +
               (BenchChip::wanted().empty() ? "" : " and " + std::string{BenchChip::wanted()});
    }
    [[nodiscard]] static Catalogue catalogue() {
        Catalogue all;
        const bool is_complete =
            all.add(MaterialId{1}, Material{.friction = 0.6F, .density = 1000.0F}) ==
                Refusal::None &&
            all.add(ShapeId{0}, Shape::ball(1.0F)) == Refusal::None &&
            all.add(ShapeId{1}, Shape::box({1.0F, 1.0F, 1.0F})) == Refusal::None &&
            all.add(ShapeId{2}, Shape::capsule(1.0F, 1.0F)) == Refusal::None;
        if (!is_complete) {
            std::exit(1);
        }
        return all;
    }
    [[nodiscard]] static Turn turn(const SceneBody& body) {
        return Turn{body.turn.x, body.turn.y, body.turn.z, body.turn.w}.normalized();
    }
    [[nodiscard]] static float weight(const SceneBody& body) {
        constexpr float kPi = 3.14159265F;
        const auto& size = body.size;
        const auto ball = 4.0F / 3.0F * kPi * size[0] * size[0] * size[0];
        switch (body.form) {
            case Form::Box: return 8.0F * size[0] * size[1] * size[2] * body.density;
            case Form::Ball: return ball * body.density;
            default: return (ball + 2.0F * kPi * size[0] * size[0] * size[1]) * body.density;
        }
    }

    void do_lead(std::size_t i, const globe::Place& place) {
        world_.lead(id(i), place, turns_[i]);
    }
    void do_step() { world_.step(); }
    [[nodiscard]] globe::Place do_place(std::size_t i) const {
        return world_.look_at(id(i))->place;
    }
    [[nodiscard]] std::size_t do_awake() const { return world_.state().memory().awake.size(); }
    [[nodiscard]] std::string do_stages() {
        std::string words;
        const auto times = world_.crew().take_times();
        for (std::size_t i = 0; i < times.size(); ++i) {
            if (times[i] > 0.0) {
                char word[64];
                std::snprintf(word, sizeof word, "%s %.1f;",
                              std::string{name(static_cast<StageId>(i))}.c_str(), times[i]);
                words += word;
            }
        }
        add_chip_times<BenchChip::Shared>(words);
        add_chip_times<BenchChip::Card>(words);
        return words;
    }
    [[nodiscard]] static BodyId id(std::size_t i) { return BodyId{static_cast<std::uint32_t>(i)}; }

    PhysicsWorld<Crew<ProcessorBackEnd, LoomBackEnd<BenchChip::Shared>,
                      LoomBackEnd<BenchChip::Card>>,
                 Gravity, Hills>
        world_;
    std::vector<Turn> turns_;
};

}  // namespace
}  // namespace vw::bench

int main(int argc, char** argv) { return vw::bench::Bench<vw::bench::OwnEngine>::main(argc, argv); }
