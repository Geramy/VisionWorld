#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Avatar/AvatarLook.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace vw::bot {

/// Bots that stand beside the start and show what people can look like: each person that comes
/// with the app once in each set of clothes. They stand in a half circle of two rows and look
/// at the middle, where newcomers arrive.
class Showcase {
public:
    static constexpr std::uint32_t kPeople = 8;
    static constexpr std::uint32_t kSets = 2;
    static constexpr std::uint32_t kBots = kPeople * kSets;
    /// Between the middle and the front row, and from there to the next.
    static constexpr float kFrontMetres = 6.5F;
    static constexpr float kRowMetres = 2.0F;
    /// Whoever walks around stays further from the middle than everybody here.
    static constexpr float kClearMetres = 12.0F;

    /// Where somebody stands, in metres to the east and south of the middle. Bots count from 0.
    [[nodiscard]] static wire::Vec3 spot(std::uint32_t number);
    /// Towards the middle.
    [[nodiscard]] static float yaw(std::uint32_t number);

    /// Nothing for those who are not part of it.
    [[nodiscard]] static std::optional<avatar::AvatarLook> look(std::uint32_t number);
    /// Such as ben or ben.beach.
    [[nodiscard]] static std::string name(const avatar::AvatarLook& look);

    /// The start of the world, or where a bot arrived when that is far from it, as on a test
    /// server without the planet.
    [[nodiscard]] static wire::WorldPosition middle(const wire::WorldPosition& arrived);
};

}  // namespace vw::bot
