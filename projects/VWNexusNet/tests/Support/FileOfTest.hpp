#pragma once

#include <gtest/gtest.h>

#include <filesystem>
#include <string>

namespace vw::nexus::test {

/// A file that no other test uses, as many of them run at the same time.
class FileOfTest {
public:
    [[nodiscard]] static std::filesystem::path named(const std::string& name) {
        const auto* const test = ::testing::UnitTest::GetInstance()->current_test_info();
        return std::filesystem::path{::testing::TempDir()} /
               (std::string{test->test_suite_name()} + "." + test->name() + "." + name);
    }
};

}  // namespace vw::nexus::test
