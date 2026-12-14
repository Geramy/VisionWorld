#include <VWLoose/Things/LooseCatalogue.hpp>

#include <VWLoose/Things/PlacedShapes.hpp>

namespace vw::loose {
namespace {

constexpr physics::MaterialId kRubber{1};
constexpr physics::MaterialId kWood{2};
constexpr physics::MaterialId kPeople{3};

constexpr physics::ShapeId kBall{1};
constexpr physics::ShapeId kCube{2};
constexpr physics::ShapeId kBody{3};

}  // namespace

physics::Catalogue LooseCatalogue::make() {
    using physics::BodyKind;
    using physics::Material;
    using physics::Shape;
    physics::Catalogue all;
    PlacedShapes::add_to(all);
    // As a football rolls over grass that is kept short.
    static_cast<void>(all.add(kRubber, Material{.friction = 0.8F, .bounce = 0.7F, .rolling = 0.06F}));
    static_cast<void>(all.add(kWood, Material{.friction = 0.5F, .bounce = 0.1F}));
    static_cast<void>(all.add(kPeople, Material{.friction = 0.5F, .bounce = 0.1F}));
    static_cast<void>(all.add(kBall, Shape::ball(0.11F)));
    static_cast<void>(all.add(kCube, Shape::box({0.2F, 0.2F, 0.2F})));
    static_cast<void>(all.add(kBody, Shape::capsule(kPersonMiddle - 0.25F, 0.25F)));

    BodyKind ball;
    ball.shape = kBall;
    ball.material = kRubber;
    ball.kilograms = 0.45F;
    static_cast<void>(all.add(number(LooseKind::Ball), ball));
    BodyKind crate;
    crate.shape = kCube;
    crate.material = kWood;
    crate.kilograms = 8.0F;
    static_cast<void>(all.add(number(LooseKind::Crate), crate));
    BodyKind placed;
    placed.shape = kCube;
    placed.material = kWood;
    placed.kilograms = 10.0F;
    static_cast<void>(all.add(number(LooseKind::Placed), placed));
    BodyKind person;
    person.shape = kBody;
    person.material = kPeople;
    person.motion = physics::Motion::Led;
    static_cast<void>(all.add(kPerson, person));
    return all;
}

bool LooseCatalogue::has(LooseKind kind) {
    return kind == LooseKind::Ball || kind == LooseKind::Crate || kind == LooseKind::Placed;
}

}  // namespace vw::loose
