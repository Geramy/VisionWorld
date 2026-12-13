#pragma once

#include <VWClientCore/Files/FileLink.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <chrono>
#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

namespace vw::client {

/// Brings the files of an import into the world, one after the other. When it goes away before
/// it is done, what has not left yet never will, and the world forgets what nothing uses.
class ImportUpload {
public:
    /// The file of the model comes last, as the world looks whether it has the others.
    ImportUpload(std::shared_ptr<FileLink> link, std::vector<FileLink::Sending> files);
    ~ImportUpload();
    ImportUpload(const ImportUpload&) = delete;
    ImportUpload& operator=(const ImportUpload&) = delete;
    ImportUpload(ImportUpload&&) = delete;
    ImportUpload& operator=(ImportUpload&&) = delete;

    /// Call it a few times a second.
    void tend(TimePoint now);

    [[nodiscard]] bool is_done() const { return !end_ && at_ == files_.size(); }
    /// How it ended when the world did not take it.
    [[nodiscard]] const std::optional<files::FileState>& end() const { return end_; }
    /// From 0 to 1.
    [[nodiscard]] float share() const;

    /// Why the world did not take it, for the player, in English.
    [[nodiscard]] static std::string_view words_for(files::FileState end);

private:
    static constexpr std::chrono::seconds kPause{3};
    static constexpr int kMostTries = 5;

    void send(std::size_t file);

    std::shared_ptr<FileLink> link_;
    std::vector<FileLink::Sending> files_;
    /// How many of them are in the world.
    std::size_t at_ = 0;
    int tries_ = 1;
    /// While it waits to begin anew.
    std::optional<TimePoint> again_at_;
    std::optional<files::FileState> end_;
};

}  // namespace vw::client
