#pragma once

#include <VWStorage/Postgres/Connection.hpp>
#include <VWStorage/Schema/SchemaUpdate.hpp>

#include <gtest/gtest.h>
#include <unistd.h>

#include <cstdlib>
#include <optional>
#include <string>

namespace vw::storage {

/// An empty database of its own for each test, on the server that VW_TEST_DATABASE
/// names. Without one the test is skipped.
class TestDatabase : public testing::Test {
protected:
    void SetUp() override {
        const auto* server = std::getenv("VW_TEST_DATABASE");
        if (server == nullptr) {
            GTEST_SKIP() << "There is no database. Run tools/database/database_check.py, or set "
                            "VW_TEST_DATABASE to a PostgreSQL that tests may make databases on";
        }
        server_ = server;
        static int count = 0;
        name_ = "vw_test_" + std::to_string(::getpid()) + "_" + std::to_string(++count);
        Connection{DatabaseAddress{server_}}.run(("CREATE DATABASE " + name_).c_str());
    }

    void TearDown() override {
        if (!name_.empty()) {
            Connection{DatabaseAddress{server_}}.run(
                ("DROP DATABASE " + name_ + " WITH (FORCE)").c_str());
        }
    }

    [[nodiscard]] const std::string& server() const { return server_; }

    /// `more` goes last and so beats what VW_TEST_DATABASE says.
    [[nodiscard]] DatabaseAddress address(const std::string& more = {}) const {
        return DatabaseAddress{server_ + " dbname=" + name_ + " " + more};
    }

    void make_tables() {
        Connection connection{address()};
        ASSERT_EQ(SchemaUpdate{connection}.run(VW_MIGRATIONS).size(),
                  static_cast<std::size_t>(SchemaUpdate::kVersion));
    }

    [[nodiscard]] std::int64_t count(const char* sql) const {
        return Connection{address()}.run(sql).integer(0, 0);
    }

private:
    std::string server_;
    std::string name_;
};

}  // namespace vw::storage
