#include <VWFiles/Shelf/DiskShelf.hpp>

#include <fstream>
#include <limits>
#include <system_error>

namespace vw::files {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kHalfWritten = ".part";
/// The name of the folder for what was locked away. No hash begins like this.
constexpr std::string_view kLocked = "locked";

bool write(const fs::path& file, ByteView content) {
    std::ofstream out{file, std::ios::binary | std::ios::trunc};
    out.write(reinterpret_cast<const char*>(content.data()), static_cast<std::streamsize>(content.size()));
    out.flush();
    return out.good();
}

/// The clocks of files and of the system differ.
ShelfList::Time written_at(const fs::directory_entry& entry) {
    const auto age = fs::file_time_type::clock::now() - entry.last_write_time();
    return ShelfList::now() - std::chrono::duration_cast<std::chrono::seconds>(age);
}

}  // namespace

DiskShelf::DiskShelf(fs::path folder, std::uint64_t room, std::uint64_t free_for_others)
    : folder_(std::move(folder)), free_for_others_(free_for_others), list_(room) {
    fs::create_directories(folder_);
    // What is there already stays, also when there is less room than before.
    ShelfList found{std::numeric_limits<std::uint64_t>::max()};
    for (auto entries = fs::recursive_directory_iterator{folder_};
         entries != fs::recursive_directory_iterator{}; ++entries) {
        const auto& entry = *entries;
        if (entry.is_directory() && entry.path().filename() == kLocked) {
            entries.disable_recursion_pending();
        }
        if (!entry.is_regular_file()) {
            continue;
        }
        if (entry.path().extension() == kHalfWritten) {
            std::error_code ignored;
            fs::remove(entry.path(), ignored);
        } else if (const auto hash = FileName::read(entry.path().filename().string())) {
            static_cast<void>(found.add(*hash, entry.file_size(), written_at(entry)));
        }
    }
    found.set_room(room);
    list_ = std::move(found);
}

fs::path DiskShelf::path_of(const FileHash& hash) const {
    const auto name = FileName::of(hash);
    return folder_ / name.substr(0, 2) / name;
}

fs::path DiskShelf::locked_path_of(const FileHash& hash) const {
    return folder_ / kLocked / FileName::of(hash);
}

bool DiskShelf::has_space_for(std::uint64_t bytes) const {
    std::error_code error;
    const auto space = fs::space(folder_, error);
    // What cannot be found out shows when it is written.
    return error || space.available >= free_for_others_ + bytes;
}

Keeping DiskShelf::do_keep(const FileHash& hash, ByteView content) {
    if (do_size(hash)) {
        return Keeping::Kept;
    }
    if (!has_space_for(content.size())) {
        return Keeping::Full;
    }
    {
        const std::scoped_lock lock{mutex_};
        if (!list_.add(hash, content.size())) {
            return Keeping::Full;
        }
    }
    const auto file = path_of(hash);
    auto half = file;
    half += kHalfWritten;
    std::error_code error;
    fs::create_directories(file.parent_path(), error);
    if (!error && write(half, content)) {
        fs::rename(half, file, error);
        if (!error) {
            fs::remove(locked_path_of(hash), error);
            return Keeping::Kept;
        }
    }
    fs::remove(half, error);
    const std::scoped_lock lock{mutex_};
    list_.remove(hash);
    return Keeping::Failed;
}

std::optional<ByteBuffer> DiskShelf::do_read(const FileHash& hash) {
    const auto size = do_size(hash);
    std::ifstream in{path_of(hash), std::ios::binary};
    if (!size) {
        return std::nullopt;
    }
    ByteBuffer content(static_cast<std::size_t>(*size));
    in.read(reinterpret_cast<char*>(content.data()), static_cast<std::streamsize>(content.size()));
    if (in.gcount() != static_cast<std::streamsize>(content.size())) {
        do_remove(hash);
        return std::nullopt;
    }
    return content;
}

std::optional<std::uint64_t> DiskShelf::do_size(const FileHash& hash) const {
    const std::scoped_lock lock{mutex_};
    return list_.size(hash);
}

void DiskShelf::do_remove(const FileHash& hash) {
    std::error_code ignored;
    fs::remove(path_of(hash), ignored);
    fs::remove(locked_path_of(hash), ignored);
    const std::scoped_lock lock{mutex_};
    list_.remove(hash);
}

void DiskShelf::do_lock_away(const FileHash& hash) {
    const auto away = locked_path_of(hash);
    std::error_code error;
    fs::create_directories(away.parent_path(), error);
    // Its time says since when it is there.
    fs::last_write_time(path_of(hash), fs::file_time_type::clock::now(), error);
    fs::rename(path_of(hash), away, error);
    const std::scoped_lock lock{mutex_};
    list_.remove(hash);
}

void DiskShelf::do_clear_locked(ShelfList::Time before) {
    std::error_code error;
    for (const auto& entry : fs::directory_iterator{folder_ / kLocked, error}) {
        if (written_at(entry) < before) {
            fs::remove(entry.path(), error);
        }
    }
}

std::uint64_t DiskShelf::do_used() const {
    const std::scoped_lock lock{mutex_};
    return list_.used();
}

void DiskShelf::do_touch(const FileHash& hash) {
    const std::scoped_lock lock{mutex_};
    list_.touch(hash);
}

std::vector<FileHash> DiskShelf::do_untouched_since(ShelfList::Time time) const {
    const std::scoped_lock lock{mutex_};
    return list_.untouched_since(time);
}

}  // namespace vw::files
