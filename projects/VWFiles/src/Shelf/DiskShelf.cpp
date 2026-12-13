#include <VWFiles/Shelf/DiskShelf.hpp>

#include <fstream>
#include <limits>
#include <system_error>

namespace vw::files {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kHalfWritten = ".part";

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
    for (const auto& entry : fs::recursive_directory_iterator{folder_}) {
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

bool DiskShelf::has_space_for(std::uint64_t bytes) const {
    std::error_code error;
    const auto space = fs::space(folder_, error);
    // What cannot be found out shows when it is written.
    return error || space.available >= free_for_others_ + bytes;
}

Keeping DiskShelf::do_keep(const FileHash& hash, ByteView content) {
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
    if (!size || !in) {
        return std::nullopt;
    }
    ByteBuffer content(static_cast<std::size_t>(*size));
    in.read(reinterpret_cast<char*>(content.data()), static_cast<std::streamsize>(content.size()));
    return in.gcount() == static_cast<std::streamsize>(content.size()) ? std::optional{std::move(content)}
                                                                       : std::nullopt;
}

std::optional<std::uint64_t> DiskShelf::do_size(const FileHash& hash) const {
    const std::scoped_lock lock{mutex_};
    return list_.size(hash);
}

void DiskShelf::do_remove(const FileHash& hash) {
    std::error_code ignored;
    fs::remove(path_of(hash), ignored);
    const std::scoped_lock lock{mutex_};
    list_.remove(hash);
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
