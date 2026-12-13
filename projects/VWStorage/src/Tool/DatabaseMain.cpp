#include <VWStorage/Mail/ReportShelf.hpp>
#include <VWStorage/Schema/SchemaUpdate.hpp>
#include <VWStorage/Tool/ReportPrinter.hpp>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <string_view>

namespace {

using vw::storage::Connection;
using vw::storage::ReportShelf;
using vw::storage::SchemaUpdate;

constexpr const char* kUsage =
    "Usage: vw_database update <folder with .sql files>   bring the tables up to date\n"
    "       vw_database version                           say how far they are\n"
    "       vw_database reports                           show what people reported\n"
    "       vw_database close-report <number>             forget one that was dealt with\n"
    "Set VW_DATABASE_FILE to a file that only you can read, or VW_DATABASE. Either holds an\n"
    "address like: host=/run/postgresql dbname=vision_world\n";

void say_version(SchemaUpdate& schema) {
    std::printf("The tables have version %lld, and this program works with %lld\n",
                static_cast<long long>(schema.version()),
                static_cast<long long>(SchemaUpdate::kVersion));
}

void update(Connection& connection, const char* folder) {
    SchemaUpdate schema{connection};
    for (const auto& name : schema.run(folder)) {
        std::printf("Ran %s\n", name.c_str());
    }
    say_version(schema);
}

void version(Connection& connection, const char*) {
    SchemaUpdate schema{connection};
    say_version(schema);
}

void reports(Connection& connection, const char*) {
    for (const auto& filed : ReportShelf{connection}.all()) {
        std::printf("%s\n", vw::storage::ReportPrinter::text_of(filed).c_str());
    }
}

void close_report(Connection& connection, const char* number) {
    const auto is_known =
        ReportShelf{connection}.close(vw::MessageId{std::strtoull(number, nullptr, 10)});
    std::puts(is_known ? "Closed" : "There is no such report");
}

int run(int argc, char** argv) {
    struct Command {
        std::string_view name;
        bool has_argument;
        void (*run)(Connection&, const char*);
    };
    constexpr std::array kCommands{
        Command{"update", true, update},
        Command{"version", false, version},
        Command{"reports", false, reports},
        Command{"close-report", true, close_report},
    };
    const std::string_view name = argc > 1 ? argv[1] : "";
    const auto* const command = std::ranges::find_if(kCommands, [&](const Command& one) {
        return one.name == name && argc == (one.has_argument ? 3 : 2);
    });
    const auto address = vw::storage::DatabaseAddress::from_environment();
    if (command == kCommands.end() || !address) {
        std::fputs(kUsage, stderr);
        return 2;
    }
    Connection connection{*address};
    command->run(connection, command->has_argument ? argv[2] : nullptr);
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
