#pragma once

#include <VWClientCore/Files/FileLink.hpp>
#include <VWFiles/Shelf/DiskShelf.hpp>
#include <VWShared/Core/TickClock.hpp>

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>

namespace vw::client {

/// Files of the world by their content: from the disk of the device, or else from the server.
/// For one thread, which may wait for the disk.
class KeptFiles {
public:
    /// What was used least recently goes when fewer than `free_for_others` bytes of the disk
    /// would be left, or more than `room` would lie in `folder`. The system may empty it while
    /// nobody uses it. Throws when there can be no such folder.
    KeptFiles(std::shared_ptr<FileLink> link, const std::filesystem::path& folder,
              std::uint64_t free_for_others, std::uint64_t room = std::numeric_limits<std::uint64_t>::max());

    /// Takes what has arrived. Call it every now and then.
    void tend(TimePoint now);

    /// Null while it is on its way. Then ask again later.
    [[nodiscard]] FileLink::Content find(const FileLink::Fetching& file, TimePoint now);

private:
    /// A file may come a moment after the thing that needs it.
    static constexpr std::chrono::seconds kBeforeNextTry{20};

    void keep(const FileLink::Fetched& file);

    std::shared_ptr<FileLink> link_;
    files::DiskShelf shelf_;
    /// What the disk would not take, until somebody asks for it.
    std::map<files::FileHash, FileLink::Content> in_hand_;
    std::map<files::FileHash, TimePoint> missing_since_;
    /// Others may fetch files over the same link.
    std::set<files::FileHash> asked_for_;
};

}  // namespace vw::client
