#pragma once

#include <VWFiles/Shelf/FileName.hpp>

#include <chrono>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

namespace vw::files {

/// What is on a shelf and how much room is left. Not for several threads at once.
class ShelfList {
public:
    using Time = std::chrono::sys_seconds;

    [[nodiscard]] static Time now() {
        return std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    }

    explicit ShelfList(std::uint64_t room) : room_(room) {}

    void set_room(std::uint64_t room) { room_ = room; }

    /// False when it does not fit.
    [[nodiscard]] bool add(const FileHash& hash, std::uint64_t size, Time touched = now());
    void touch(const FileHash& hash);
    void remove(const FileHash& hash);

    [[nodiscard]] std::optional<std::uint64_t> size(const FileHash& hash) const;
    [[nodiscard]] std::vector<FileHash> untouched_since(Time time) const;
    [[nodiscard]] std::uint64_t used() const { return used_; }

private:
    struct File {
        std::uint64_t size = 0;
        Time touched;
    };

    std::uint64_t room_;
    std::uint64_t used_ = 0;
    std::map<FileHash, File> files_;
};

}  // namespace vw::files
