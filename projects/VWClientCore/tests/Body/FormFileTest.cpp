#include "FormBytes.hpp"
#include "PersonBytes.hpp"

#include <VWClientCore/Body/BodyMath.hpp>

#include <gtest/gtest.h>

#include <functional>
#include <limits>
#include <random>

namespace vw::client {
namespace {

using avatar::AvatarLook;
using avatar::Bone;
using avatar::LookSlider;
using avatar::LookSlot;
using avatar::Skeleton;
using avatar::Vector3;

/// Three points on the chest, the left toes and the left hand of somebody who stands.
PersonBytes three_points() {
    PersonBytes person;
    person.low = {0.0F, 0.0F, -0.5F};
    person.size = {1.0F, 2.0F, 1.0F};
    const std::array bones{Bone::UpperChest, Bone::LeftToes, Bone::LeftHand};
    for (std::size_t i = 0; i < bones.size(); ++i) {
        const auto place = BodyShape{}.place(bones[i]);
        person.points[i].place = {static_cast<std::uint16_t>(place.x * 65535.0F),
                                  static_cast<std::uint16_t>(place.y / 2.0F * 65535.0F),
                                  static_cast<std::uint16_t>((place.z + 0.5F) * 65535.0F)};
        person.points[i].bones = {static_cast<std::uint8_t>(bones[i]), 0, 0, 0};
        person.points[i].weights = {255, 0, 0, 0};
    }
    return person;
}

Vector3 place_of(const FormedBody& body, std::size_t point) {
    const auto& [x, y, z] = body.points[point].place;
    return body.low + Vector3{static_cast<float>(x) * body.size.x, static_cast<float>(y) * body.size.y,
                              static_cast<float>(z) * body.size.z} *
                          (1.0F / 65535.0F);
}

void expect_near(const Vector3& found, const Vector3& wanted, float metres = 0.0002F) {
    EXPECT_NEAR(found.x, wanted.x, metres);
    EXPECT_NEAR(found.y, wanted.y, metres);
    EXPECT_NEAR(found.z, wanted.z, metres);
}

class FormFileTest : public testing::Test {
protected:
    [[nodiscard]] FormedBody with(LookSlider slider, float amount) const {
        AvatarLook look;
        look.set_slider(slider, amount);
        return form_->apply(*person_, look);
    }

    std::optional<PersonFile> person_ = PersonFile::read(three_points().bytes());
    std::optional<FormFile> form_ = FormFile::read(FormBytes{*person_}.bytes(), *person_);
};

TEST_F(FormFileTest, ChangesNothingWithoutASlider) {
    const auto body = form_->apply(*person_, {});
    EXPECT_EQ(body.low, person_->low());
    EXPECT_EQ(body.size, person_->size());
    for (std::size_t i = 0; i < body.points.size(); ++i) {
        EXPECT_EQ(std::memcmp(&body.points[i], &person_->points()[i], sizeof(PersonFile::Point)), 0);
    }
}

TEST_F(FormFileTest, MovesPointsHalfwayWithHalfASlider) {
    const auto before = form_->apply(*person_, {});
    // FormBytes moves point 1 by 10 cm to the front for a full belly, and nothing else.
    expect_near(place_of(with(LookSlider::Belly, 1.0F), 1) - place_of(before, 1), {0.0F, 0.0F, 0.1F});
    expect_near(place_of(with(LookSlider::Belly, 0.5F), 1) - place_of(before, 1), {0.0F, 0.0F, 0.05F}, 0.0005F);
    expect_near(place_of(with(LookSlider::Belly, 1.0F), 2), place_of(before, 2));
    expect_near(place_of(with(LookSlider::Belly, -1.0F), 1), place_of(before, 1));
}

TEST_F(FormFileTest, TakesTheEyesAlong) {
    const auto body = with(LookSlider::Belly, 1.0F);
    expect_near(body.shape.place(Bone::LeftEye) - person_->shape().place(Bone::LeftEye), {0.01F, 0.0F, 0.0F});
    expect_near(body.shape.place(Bone::Head), person_->shape().place(Bone::Head));
}

TEST_F(FormFileTest, ATallPersonIsLargerEverywhere) {
    const auto body = with(LookSlider::Height, 1.0F);
    const auto larger = body.shape.leg_length() / person_->shape().leg_length();
    EXPECT_GT(larger, 1.1F);
    EXPECT_NEAR(body.shape.eye_height() / person_->shape().eye_height(), larger, 0.01F);
    EXPECT_NEAR(body.move_size / person_->move_size(), larger, 0.003F);
}

TEST_F(FormFileTest, PointsStayAtTheirBones) {
    const std::array bones{Bone::UpperChest, Bone::LeftToes, Bone::LeftHand};
    for (const auto slider : {LookSlider::Height, LookSlider::ArmLength, LookSlider::LegLength,
                              LookSlider::TorsoLength, LookSlider::ShoulderWidth, LookSlider::HipWidth}) {
        for (const auto amount : {-1.0F, 1.0F}) {
            const auto body = with(slider, amount);
            for (std::size_t i = 0; i < bones.size(); ++i) {
                expect_near(place_of(body, i), body.shape.place(bones[i]), 0.0005F);
            }
        }
    }
}

TEST_F(FormFileTest, LongArmsDoNotMoveTheLegs) {
    const auto body = with(LookSlider::ArmLength, 1.0F);
    const auto& before = person_->shape();
    EXPECT_GT(body.shape.place(Bone::LeftHand).x, before.place(Bone::LeftHand).x + 0.03F);
    expect_near(body.shape.place(Bone::LeftFoot), before.place(Bone::LeftFoot));
    EXPECT_NEAR(body.shape.place(Bone::LeftLowerArmTwist).x,
                (body.shape.place(Bone::LeftLowerArm).x + body.shape.place(Bone::LeftHand).x) / 2, 0.001F);
}

TEST_F(FormFileTest, TellsWhatIsThere) {
    EXPECT_TRUE(form_->has(LookSlider::Belly));
    EXPECT_TRUE(form_->has(LookSlider::ArmLength));
    EXPECT_FALSE(form_->has(LookSlider::NoseTip));
    EXPECT_EQ(form_->slot_of(0), LookSlot::Skin);
    EXPECT_EQ(form_->color_of(LookSlot::Skin), (Vector3{0.6F, 0.3F, 0.2F}));
    EXPECT_FALSE(form_->color_of(LookSlot::Eyes));
}

TEST_F(FormFileTest, RefusesFilesThatWereCutShortOrAreTooLong) {
    auto bytes = FormBytes{*person_}.bytes();
    for (std::size_t length = 0; length < bytes.size(); ++length) {
        EXPECT_FALSE(FormFile::read(std::span{bytes}.first(length), *person_)) << length;
    }
    bytes.push_back(std::byte{0});
    EXPECT_FALSE(FormFile::read(bytes, *person_));
}

TEST_F(FormFileTest, RefusesTheFileOfAnotherPerson) {
    auto other = three_points();
    other.points[0].tint = {1, 2, 3};
    EXPECT_FALSE(FormFile::read(FormBytes{*person_}.bytes(), *PersonFile::read(other.bytes())));
}

struct Damage {
    const char* name;
    std::function<void(FormBytes&)> apply;
};

class FormFileDamageTest : public testing::TestWithParam<Damage> {};

TEST_P(FormFileDamageTest, IsRefused) {
    const auto person = PersonFile::read(three_points().bytes());
    FormBytes form{*person};
    GetParam().apply(form);
    EXPECT_FALSE(FormFile::read(form.bytes(), *person));
}

constexpr auto kNotANumber = std::numeric_limits<float>::quiet_NaN();

INSTANTIATE_TEST_SUITE_P(
    Damages, FormFileDamageTest,
    testing::Values(Damage{"OtherVersion", [](auto& f) { f.version = 2; }},
                    Damage{"UnknownSlot", [](auto& f) { f.slot = 16; }},
                    Damage{"ColorThatGlows", [](auto& f) { f.colors[3].x = 2.0F; }},
                    Damage{"MoveSizeIsNotANumber", [](auto& f) { f.move_size = kNotANumber; }},
                    Damage{"UnknownSlider", [](auto& f) { f.slider = 52; }},
                    Damage{"NoSuchEnd", [](auto& f) { f.is_high = 2; }},
                    Damage{"MovesOutside", [](auto& f) { f.moves_of_slide = {0, 2}; }},
                    Damage{"MovesThatWrapAround", [](auto& f) { f.moves_of_slide = {0xFFFF'FFFF, 2}; }},
                    Damage{"PointOutside", [](auto& f) { f.step = 3; }},
                    Damage{"EyeIsNotANumber", [](auto& f) { f.bones[1].z = kNotANumber; }},
                    Damage{"EyeFarAway", [](auto& f) { f.bones[0].y = 5.0F; }}),
    [](const auto& damage) { return std::string{damage.param.name}; });

TEST_F(FormFileTest, NeverWritesOutsideForADamagedFile) {
    const auto whole = FormBytes{*person_}.bytes();
    AvatarLook look;
    for (std::size_t i = 0; i < Skeleton::kSliders.size(); ++i) {
        look.set_slider(Skeleton::kSliders.id_at(i), i % 2 == 0 ? 1.0F : -1.0F);
    }
    std::mt19937 random{1};
    for (int attempt = 0; attempt < 5'000; ++attempt) {
        auto bytes = whole;
        for (int change = 0; change < 3; ++change) {
            bytes[random() % bytes.size()] = static_cast<std::byte>(random());
        }
        if (const auto form = FormFile::read(bytes, *person_)) {
            EXPECT_EQ(form->apply(*person_, look).points.size(), 3U);
        }
    }
}

}  // namespace
}  // namespace vw::client
