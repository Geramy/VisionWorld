#pragma once

#include <VWClientCore/Import/ImportUpload.hpp>
#include <VWShared/Core/Sha256.hpp>

#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace vw::client {

/// Brings the player's painted skin into the world before anybody is told of it. For the
/// network thread.
class SkinUpload {
public:
    /// All files of a skin, with its SkinFile last. Empty when this device does not have it.
    using Files = std::function<std::vector<FileLink::Sending>(const Sha256::Digest& skin)>;

    enum class State : std::uint8_t {
        /// Also while the world has no room for it: that may change.
        Underway,
        Done,
        /// It will never take it.
        Refused,
    };

    SkinUpload(std::shared_ptr<FileLink> link, Files files) : link_(std::move(link)), files_(std::move(files)) {}

    /// Call it again and again until it is done. Another skin takes the place of the one before.
    [[nodiscard]] State bring(const Sha256::Digest& skin, TimePoint now);

private:
    static constexpr std::chrono::minutes kPause{1};

    std::shared_ptr<FileLink> link_;
    Files files_;
    std::optional<Sha256::Digest> skin_;
    /// Empty while it waits to begin anew.
    std::optional<ImportUpload> upload_;
    TimePoint begins_at_{};
};

}  // namespace vw::client
