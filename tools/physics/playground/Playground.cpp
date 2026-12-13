#include "Playground.hpp"

#include <algorithm>
#include <chrono>
#include <thread>

namespace vw::playground {
namespace {

constexpr MaterialId kGrass{0};
constexpr MaterialId kRubber{1};
constexpr MaterialId kWood{2};
constexpr MaterialId kIron{3};

[[nodiscard]] Catalogue catalogue() {
    Catalogue all;
    const bool is_complete =
        all.add(kGrass, Material{.friction = 0.8F, .rolling = 0.02F}) == Refusal::None &&
        all.add(kRubber, {.friction = 0.9F, .bounce = 0.7F, .density = 120.0F, .rolling = 0.01F}) ==
            Refusal::None &&
        all.add(kWood, {.friction = 0.6F, .bounce = 0.1F, .density = 600.0F, .rolling = 0.02F}) ==
            Refusal::None &&
        all.add(kIron, {.friction = 0.4F, .bounce = 0.2F, .density = 7800.0F, .rolling = 0.005F}) ==
            Refusal::None &&
        all.add(ShapeId{1}, Shape::ball(0.15F)) == Refusal::None &&
        all.add(ShapeId{2}, Shape::box({0.25F, 0.25F, 0.25F})) == Refusal::None &&
        all.add(ShapeId{3}, Shape::capsule(0.3F, 0.15F)) == Refusal::None &&
        all.add(ShapeId{4}, Shape::box({0.5F, 0.05F, 0.15F})) == Refusal::None &&
        all.add(kBall, {.shape = ShapeId{1}, .material = kRubber}) == Refusal::None &&
        all.add(kBox, {.shape = ShapeId{2}, .material = kWood}) == Refusal::None &&
        all.add(kCapsule, {.shape = ShapeId{3}, .material = kWood}) == Refusal::None &&
        all.add(kPlank, {.shape = ShapeId{4}, .material = kWood}) == Refusal::None &&
        all.add(kHeavyBall, {.shape = ShapeId{1}, .material = kIron}) == Refusal::None;
    if (!is_complete) {
        std::abort();
    }
    return all;
}

[[nodiscard]] unsigned threads() {
    return std::clamp(std::thread::hardware_concurrency() / 2, 1U, 4U);
}

}  // namespace

Playground::Playground()
    : up_(globe::Vector{0.36, 0.48, 0.8}.normalized()),
      east_(globe::Vector{0.0, 1.0, 0.0}.cross(up_).normalized()),
      north_(up_.cross(east_)),
      middle_(globe::Place::above(up_, 0.0)),
      meadow_(up_),
      world_(catalogue(), Settings{.ground = kGrass}, Crew{ProcessorBackEnd{threads()}}, Gravity{},
             meadow_) {}

void Playground::put(KindId kind, const globe::Vector& way, const Turn& turn, const Real3& speed) {
    const auto place = middle_.from_centre() + east_ * way.x + north_ * way.z + up_ * way.y;
    if (world_.put({.card = {BodyId{next_}, kind}, .made = {}, .place = globe::Place::at(place),
                    .turn = turn, .speed = speed, .spin = {}}) == Refusal::None) {
        ++next_;
    }
}

void Playground::build_tower(int boxes) {
    for (int i = 0; i < boxes; ++i) {
        put(kBox, {-3.0, 0.25 + 0.5 * i, 0.0}, Turn::upright(up(), Real3::from(east_)));
    }
}

void Playground::build_pyramid(int rows) {
    for (int row = 0; row < rows; ++row) {
        for (int i = 0; i < rows - row; ++i) {
            put(kBox, {1.0 + 0.52 * (i + 0.5 * row), 0.25 + 0.5 * row, 0.0}, Turn::upright(up(), Real3::from(east_)));
        }
    }
}

/// Planks, always one across the gap of the two below it.
void Playground::build_wall() {
    for (int row = 0; row < 16; ++row) {
        for (int i = 0; i < 6; ++i) {
            put(kPlank, {-3.0 + 1.02 * i + (row % 2 == 0 ? 0.0 : 0.51), 0.05 + 0.1 * row, 12.0},
                Turn::upright(up(), Real3::from(east_)));
        }
    }
}

void Playground::drop_heap(int things) {
    for (int i = 0; i < things; ++i) {
        const auto kind = KindId{static_cast<std::uint16_t>(1 + i % 4)};
        const auto turn = Turn::upright(up(), Real3::from(east_)).turned_by(
            {0.3F * static_cast<float>(i % 5), 0.2F * static_cast<float>(i % 7), 0.1F});
        put(kind, {0.8 * (i % 6) - 2.0, 4.0 + 0.8 * (i / 36), 5.0 + 0.8 * (i / 6 % 6)}, turn);
    }
}

void Playground::clear() {
    held_.reset();
    for (auto i = first_; i < next_; ++i) {
        world_.remove(BodyId{i});
    }
    first_ = next_;
}

void Playground::throw_ball(const Real3& from, const Real3& speed, bool is_heavy) {
    const globe::Vector way = from.wide();
    put(is_heavy ? kHeavyBall : kBall, {way.dot(east_), way.dot(up_), way.dot(north_)}, {}, speed);
}

void Playground::take(BodyId body) {
    if (const auto view = world_.look_at(body)) {
        held_ = body;
        wanted_ = Real3::from(view->place - middle_);
    }
}

void Playground::hold_at(const Real3& place) { wanted_ = place; }

void Playground::step() {
    const auto began = std::chrono::steady_clock::now();
    if (const auto view = held_ ? world_.look_at(*held_) : std::nullopt) {
        constexpr float kFastest = 15.0F;
        constexpr float kPerSecond = 15.0F;
        auto speed = (wanted_ - Real3::from(view->place - middle_)) * kPerSecond;
        const auto size = speed.length();
        if (size > kFastest) {
            speed = speed * (kFastest / size);
        }
        world_.correct(*held_, view->place, view->turn, speed, view->spin * 0.9F);
    }
    world_.step();
    const std::chrono::duration<double, std::milli> took = std::chrono::steady_clock::now() - began;
    milliseconds_ += (took.count() - milliseconds_) * 0.05;
}

std::vector<Playground::Seen> Playground::look() const {
    std::vector<Seen> all;
    for (auto i = first_; i < next_; ++i) {
        if (const auto view = world_.look_at(BodyId{i})) {
            all.push_back({view->card.body, view->card.kind, Real3::from(view->place - middle_),
                           view->turn, view->is_asleep});
        }
    }
    return all;
}

}  // namespace vw::playground
