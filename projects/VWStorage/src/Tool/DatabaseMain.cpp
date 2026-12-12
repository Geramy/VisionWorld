#include <VWStorage/Schema/SchemaUpdate.hpp>

#include <cstdio>
#include <exception>
#include <string_view>

namespace {

constexpr const char* kUsage =
    "Usage: vw_database update <folder with .sql files>   bring the tables up to date\n"
    "       vw_database version                           say how far they are\n"
    "Set VW_DATABASE_FILE to a file that only you can read, or VW_DATABASE. Either holds an\n"
    "address like: host=/run/postgresql dbname=vision_world\n";

int run(int argc, char** argv) {
    using vw::storage::SchemaUpdate;
    const std::string_view command = argc > 1 ? argv[1] : "";
    const auto wants_update = command == "update" && argc == 3;
    if (!wants_update && !(command == "version" && argc == 2)) {
        std::fputs(kUsage, stderr);
        return 2;
    }
    const auto address = vw::storage::DatabaseAddress::from_environment();
    if (!address) {
        std::fputs(kUsage, stderr);
        return 2;
    }
    vw::storage::Connection connection{*address};
    SchemaUpdate schema{connection};
    if (wants_update) {
        for (const auto& name : schema.run(argv[2])) {
            std::printf("Ran %s\n", name.c_str());
        }
    }
    std::printf("The tables have version %lld, and this program works with %lld\n",
                static_cast<long long>(schema.version()),
                static_cast<long long>(SchemaUpdate::kVersion));
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        return run(argc, argv);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
