#pragma once

#include <VWFiles/Shelf/FileName.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace vw::files {

/// What files are called in a bucket.
struct BucketNames {
    static constexpr std::string_view kFiles = "files/";
    /// An empty file with the name of one that was locked away. When it came says since when.
    static constexpr std::string_view kMarks = "locked/";

    [[nodiscard]] static std::string file(const FileHash& hash) {
        return std::string{kFiles} + FileName::of(hash);
    }
    [[nodiscard]] static std::string mark(const FileHash& hash) {
        return std::string{kMarks} + FileName::of(hash);
    }
    /// Empty when it is not from us.
    [[nodiscard]] static std::optional<FileHash> read(std::string_view name) {
        return FileName::read(name.substr(name.find('/') + 1));
    }
};

}  // namespace vw::files
