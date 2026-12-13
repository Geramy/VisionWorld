#include "FormBytes.hpp"
#include "PersonBytes.hpp"

#include <VWClientCore/Body/BoneFrames.hpp>
#include <VWClientCore/Body/BuildRule.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::client {
namespace {

using avatar::AvatarLook;
using avatar::Bone;
using avatar::LookSlider;

AvatarLook look_with(std::initializer_list<std::pair<LookSlider, float>> sliders) {
    AvatarLook look;
    for (const auto& [slider, amount] : sliders) {
        look.set_slider(slider, amount);
    }
    return look;
}

class BuildRuleTest : public testing::Test {
protected:
    /// The first point is at the front of the belly, and the slider Belly moves it on by 10 cm.
    BuildRuleTest() {
        PersonBytes person;
        person.low = {-0.5F, 0.0F, -0.5F};
        person.size = {1.0F, 2.0F, 1.0F};
        for (auto& point : person.points) {
            // The middle of the sole.
            const auto foot = BodyShape{}.place(Bone::LeftFoot);
            point.place = {static_cast<std::uint16_t>((foot.x + 0.5F) * 65535.0F), 0,
                           static_cast<std::uint16_t>((foot.z + 0.5F) * 65535.0F)};
            point.bones = {static_cast<std::uint8_t>(Bone::LeftFoot), 0, 0, 0};
            point.weights = {255, 0, 0, 0};
        }
        const auto hips = BodyShape{}.place(Bone::Hips);
        person.points[0].bones[0] = static_cast<std::uint8_t>(Bone::Spine);
        person.points[0].place = {32768, 33000, static_cast<std::uint16_t>((hips.z + 0.2F + 0.5F) * 65535.0F)};
        person_ = PersonFile::read(person.bytes());
        FormBytes form{*person_};
        form.step = 0;
        form_ = FormFile::read(form.bytes(), *person_);
        rule_ = BuildRule{*person_, *form_};
    }

    std::optional<PersonFile> person_;
    std::optional<FormFile> form_;
    BuildRule rule_;
};

TEST_F(BuildRuleTest, NobodyChangesWithoutASlider) {
    EXPECT_EQ(rule_.of({}).taller, 1.0F);
    EXPECT_EQ(rule_.of({}).broader, 1.0F);
    EXPECT_EQ(BuildRule{}.of(look_with({{LookSlider::Height, 1.0F}})).taller, 1.0F);
}

TEST_F(BuildRuleTest, IsAsTallAsTheOwnBodyWillBe) {
    for (const auto& look : {look_with({{LookSlider::Height, 1.0F}}), look_with({{LookSlider::Height, -0.5F}}),
                             look_with({{LookSlider::LegLength, 1.0F}, {LookSlider::TorsoLength, -1.0F}}),
                             look_with({{LookSlider::Height, 0.6F}, {LookSlider::LegLength, 0.7F}})}) {
        const auto own = form_->apply(*person_, look).shape.eye_height();
        EXPECT_NEAR(rule_.of(look).taller, own / person_->shape().eye_height(), 0.01F);
    }
}

TEST_F(BuildRuleTest, ABellyMakesBroader) {
    EXPECT_NEAR(rule_.of(look_with({{LookSlider::Belly, 1.0F}})).broader, 1.5F, 0.01F);
    EXPECT_NEAR(rule_.of(look_with({{LookSlider::Belly, 0.5F}})).broader, 1.25F, 0.01F);
    EXPECT_EQ(rule_.of(look_with({{LookSlider::Belly, -1.0F}})).broader, 1.0F);
    EXPECT_EQ(rule_.of(look_with({{LookSlider::Height, 1.0F}})).broader, 1.0F);
}

TEST_F(BuildRuleTest, BroaderPeopleStandWhereTheyStoodAndAreNoTaller) {
    const avatar::Vector3 feet{5.0F, 1.0F, -3.0F};
    std::array<BoneFrames::Frame, BoneFrames::kCount> frames{};
    frames.fill({{1, 0, 0, feet.x, 0, 1, 0, feet.y, 0, 0, 1, feet.z}});
    BoneFrames::broaden(feet, 1.5F, frames);
    const auto side = frames.back().place_of({0.2F, 1.7F, -0.1F});
    EXPECT_NEAR(side.x, feet.x + 0.3F, 1e-5F);
    EXPECT_NEAR(side.y, feet.y + 1.7F, 1e-5F);
    EXPECT_NEAR(side.z, feet.z - 0.15F, 1e-5F);
}

}  // namespace
}  // namespace vw::client
