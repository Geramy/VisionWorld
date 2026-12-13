#pragma once

#include <VWClient/Render/PersonBody.hpp>
#include <VWClientCore/Body/Hanging.hpp>

#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// Sets the bones of all that people wear, after their own bones: what one wears may hang on
/// somebody else.
class WornBones {
public:
    struct Wearer {
        PlayerId player{};
        const PersonBody* body = nullptr;
        /// Where each thing hangs in this frame. Those beyond the end are where they belong.
        std::span<const Hanging> hangings;
        /// Their own bones, and behind them room for count_of(body) more.
        BoneFrames::Frame* bones = nullptr;
    };

    /// How many bones somebody needs in this body.
    [[nodiscard]] static std::size_t count_of(const PersonBody& body);
    [[nodiscard]] static std::size_t count_of(std::span<const PersonBody* const> bodies);

    void clear() { wearers_.clear(); }
    /// All who are drawn, with their own bones already in place.
    void add(const Wearer& wearer) { wearers_.push_back(wearer); }
    void write() const;

    /// Where a thing hangs if it changes to another bone right now, without a jump. Empty for
    /// somebody who is not drawn or does not wear so many things.
    [[nodiscard]] std::optional<Hanging> moved_onto(PlayerId player, std::size_t thing, avatar::Bone other) const;

private:
    [[nodiscard]] const Wearer* find(PlayerId player) const;
    [[nodiscard]] static Hanging hanging_of(const Wearer& wearer, std::size_t thing);

    std::vector<Wearer> wearers_;
};

}  // namespace vw::client
