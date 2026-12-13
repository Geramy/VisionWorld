#pragma once

#include "../Ownership/LandTown.hpp"

#include <VWShared/Things/CityFrame.hpp>

namespace vw::server {

/// Ann's city with Ann in it, and Bob beside her.
class BuildingTown : public LandTown {
protected:
    static constexpr std::int32_t kColumn = 3;
    static constexpr std::int32_t kRow = -2;
    static inline const land::CityPlace kCity = kCities.at(kColumn, kRow);

    void SetUp() override {
        LandTown::SetUp();
        for (const auto peer : {kAnn, kBob}) {
            ASSERT_TRUE(enter(peer));
            stand(peer, ground_at(kColumn, kRow, 300, 300));
        }
        claim(kAnn, kCity);
        step();
    }

    /// Standing on the ground.
    [[nodiscard]] things::ThingPose standing_at(float x, float z) {
        auto middle = things::CityFrame{kCity}.local(ground_at(kColumn, kRow, x, z));
        middle.y += 0.5F;
        return {.place = things::ThingPlace::at(middle)};
    }

    packets::VWLandAnswerPacket build(PeerId peer, const things::ThingRequest& deed) {
        const auto request = ++last_request_;
        const packets::VWThingRequestPacket packet{request, deed};
        if (const auto answer = desk_->build(*sessions_.find(peer), packet, ground_, now_)) {
            return *answer;
        }
        step();
        return transport_.heard[peer].answers.at(request);
    }
    ThingId place(PeerId peer, const things::ThingPose& pose, const things::ThingForm& form = {}) {
        const auto answer = build(peer, things::PlaceThing{.city = kCity, .form = form, .pose = pose});
        EXPECT_FALSE(answer.refusal());
        EXPECT_NE(answer.made(), 0U);
        return ThingId{answer.made()};
    }
    /// What the player sees of it.
    [[nodiscard]] const things::Thing* seen(PeerId peer, ThingId id) {
        for (const auto& [square, things] : transport_.heard[peer].things) {
            if (const auto found = things.find(id); found != things.end()) {
                return &found->second;
            }
        }
        return nullptr;
    }

    /// As the running server does it, which gets an order again until it is done.
    void carry_out(const auto& order) {
        EXPECT_FALSE(desk_->carries_out({.id = 1, .what = order}));
        step();
        EXPECT_TRUE(desk_->carries_out({.id = 1, .what = order}));
        step();
    }

    std::uint32_t last_request_ = 1'000;
};

}  // namespace vw::server
