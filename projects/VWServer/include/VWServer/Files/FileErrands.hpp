#pragma once

#include <VWFiles/Arrival/IncomingFile.hpp>
#include <VWShared/Files/FileKind.hpp>
#include <VWShared/Things/ModelFacts.hpp>

#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <set>
#include <variant>
#include <vector>

namespace vw::server {

using FileContent = std::shared_ptr<const ByteBuffer>;

/// What the thread of the files is asked to do, and what came of it.
struct KeepFile {
    files::IncomingFile file;
    files::FileKind kind;
    /// The world lost it. Its pages may be lost as well, and come after it.
    bool is_sought = false;
};
struct ReadFile {
    files::FileHash hash;
};
/// Whether a model that is there already can be imported.
struct CheckModel {
    files::FileHash hash;
};
struct RemoveFiles {
    std::vector<files::FileHash> files;
};
/// Removes what nobody needs and nobody touched for a while.
struct SweepFiles {
    std::set<files::FileHash> needed;
    std::chrono::sys_seconds untouched_since;
};
using FileErrand = std::variant<KeepFile, ReadFile, CheckModel, RemoveFiles, SweepFiles>;

struct FileSettled {
    files::FileHash hash;
    /// How much of it waited.
    std::uint32_t size = 0;
    files::FileState state{};
    /// Of a model that is kept.
    std::optional<things::ModelFacts> model{};
};
struct FileWasRead {
    files::FileHash hash;
    /// Null when nobody has it.
    FileContent content;
};
struct FilesRemoved {};
using FileNews = std::variant<FileSettled, FileWasRead, FilesRemoved>;

}  // namespace vw::server
