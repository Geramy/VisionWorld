#include <VWFiles/Shelf/DiskShelf.hpp>
#include <VWFiles/Shelf/MemoryShelf.hpp>

#include <gtest/gtest.h>

#include <fstream>
#include <string>

namespace vw::files {
namespace {

ByteBuffer file(std::size_t size, int content) { return ByteBuffer(size, static_cast<std::byte>(content)); }

/// A new folder that is gone afterwards.
class Folder {
public:
    Folder()
        : path_(std::filesystem::temp_directory_path() /
                ("vw_shelf_" + std::string{testing::UnitTest::GetInstance()->current_test_info()->name()} +
                 std::to_string(testing::UnitTest::GetInstance()->random_seed()))) {
        std::filesystem::remove_all(path_);
    }
    ~Folder() { std::filesystem::remove_all(path_); }
    Folder(const Folder&) = delete;
    Folder& operator=(const Folder&) = delete;

    [[nodiscard]] const std::filesystem::path& path() const { return path_; }

private:
    std::filesystem::path path_;
};

template <typename Shelf>
void keeps_each_file_once(Shelf& shelf) {
    const auto wood = file(1000, 1);
    EXPECT_EQ(shelf.keep(wood), Keeping::Kept);
    EXPECT_EQ(shelf.keep(wood), Keeping::Kept);
    EXPECT_EQ(shelf.used(), 1000U);
    EXPECT_EQ(shelf.read(Sha256::of(wood)), wood);
    EXPECT_EQ(shelf.size(Sha256::of(wood)), 1000U);
    EXPECT_FALSE(shelf.read(Sha256::of(file(1000, 2))));
    EXPECT_EQ(shelf.keep(file(1001, 2)), Keeping::Full);
    EXPECT_EQ(shelf.keep(file(1000, 2)), Keeping::Kept);
    shelf.remove(Sha256::of(wood));
    EXPECT_FALSE(shelf.read(Sha256::of(wood)));
    EXPECT_EQ(shelf.used(), 1000U);
}

TEST(FileShelfTest, MemoryKeepsEachFileOnceUntilItIsFull) {
    MemoryShelf shelf{2000};
    keeps_each_file_once(shelf);
}

TEST(FileShelfTest, DiskKeepsEachFileOnceUntilItIsFull) {
    const Folder folder;
    DiskShelf shelf{folder.path(), 2000};
    keeps_each_file_once(shelf);
}

TEST(FileShelfTest, DiskFindsItsFilesAgain) {
    const Folder folder;
    const auto wood = file(1000, 1);
    EXPECT_EQ(DiskShelf(folder.path(), 2000).keep(wood), Keeping::Kept);
    const auto name = FileName::of(Sha256::of(wood));
    const auto half = folder.path() / name.substr(0, 2) / (name + ".part");
    std::ofstream{half} << "half";
    DiskShelf shelf{folder.path(), 500};
    EXPECT_FALSE(std::filesystem::exists(half));
    EXPECT_EQ(shelf.used(), 1000U);
    EXPECT_EQ(shelf.read(Sha256::of(wood)), wood);
    EXPECT_EQ(shelf.keep(file(1, 2)), Keeping::Full);
}

TEST(FileShelfTest, DiskGivesNothingThatWasChanged) {
    const Folder folder;
    const auto wood = file(1000, 1);
    DiskShelf shelf{folder.path(), 2000};
    EXPECT_EQ(shelf.keep(wood), Keeping::Kept);
    const auto name = FileName::of(Sha256::of(wood));
    std::ofstream{folder.path() / name.substr(0, 2) / name} << std::string(1000, 'x');
    EXPECT_FALSE(shelf.read(Sha256::of(wood)));
}

TEST(FileShelfTest, DiskLeavesSpaceToOthers) {
    const Folder folder;
    const auto all = std::filesystem::space(std::filesystem::temp_directory_path()).capacity;
    DiskShelf shelf{folder.path(), 2000, all};
    EXPECT_EQ(shelf.keep(file(1000, 1)), Keeping::Full);
    EXPECT_EQ(shelf.used(), 0U);
}

TEST(FileShelfTest, NamesAreTheHash) {
    const auto hash = Sha256::of(file(3, 7));
    EXPECT_EQ(FileName::read(FileName::of(hash)), hash);
    EXPECT_FALSE(FileName::read("../../etc/passwd"));
    EXPECT_FALSE(FileName::read(std::string(63, 'a') + "G"));
}

}  // namespace
}  // namespace vw::files
