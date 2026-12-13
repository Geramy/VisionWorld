#pragma once

#include <VWClientCore/Friends/FriendsView.hpp>
#include <VWClientCore/Options/Option.hpp>
#include <VWShared/Land/LandOwner.hpp>
#include <VWShared/Land/LandRequest.hpp>

#include <functional>
#include <string>
#include <vector>

namespace vw::client {

/// Someone who may get land from the player.
struct Heir {
    land::LandOwner who;
    std::string name;

    /// Friends, those who are here first, and then the groups of the player.
    [[nodiscard]] static std::vector<Heir> of(const FriendsView& view);
};

/// To give land away, in three steps: to whom, a warning, and only then for good.
class GiveOption {
public:
    using Heirs = std::function<std::vector<Heir>()>;
    using Request = std::function<void(const land::LandRequest&)>;

    /// Both are called whenever the options are looked at or chosen.
    [[nodiscard]] static Option make(Heirs heirs, Request request);
};

}  // namespace vw::client
