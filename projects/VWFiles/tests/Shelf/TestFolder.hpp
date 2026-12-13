#pragma once

#include <gtest/gtest.h>

#include <filesystem>
#include <string>

namespace vw::files {

/// A new folder that is gone afterwards.
class TestFolder {
public:
    TestFolder()
        : path_(std::filesystem::temp_directory_path() /
                ("vw_shelf_" + std::string{testing::UnitTest::GetInstance()->current_test_info()->name()} +
                 std::to_string(testing::UnitTest::GetInstance()->random_seed()))) {
        std::filesystem::remove_all(path_);
    }
    ~TestFolder() { std::filesystem::remove_all(path_); }
    TestFolder(const TestFolder&) = delete;
    TestFolder& operator=(const TestFolder&) = delete;

    [[nodiscard]] const std::filesystem::path& path() const { return path_; }

private:
    std::filesystem::path path_;
};

}  // namespace vw::files
