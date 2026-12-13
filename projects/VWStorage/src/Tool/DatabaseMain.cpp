#include <VWFiles/Shelf/FileName.hpp>
#include <VWStorage/Mail/OrderShelf.hpp>
#include <VWStorage/Mail/ReportShelf.hpp>
#include <VWStorage/Schema/SchemaUpdate.hpp>
#include <VWStorage/Tool/ModelTable.hpp>
#include <VWStorage/Tool/ReportPrinter.hpp>
#include <VWStorage/Tool/ThingList.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

namespace {

using Arguments = std::span<const char* const>;
using vw::storage::Connection;
using vw::storage::OrderShelf;
using vw::storage::ReportShelf;
using vw::storage::SchemaUpdate;

constexpr const char* kUsage =
    "Usage: vw_database update <folder with .sql files>   bring the tables up to date\n"
    "       vw_database version                           say how far they are\n"
    "       vw_database reports                           show what people reported\n"
    "       vw_database close-report <number>             forget one that was dealt with\n"
    "       vw_database suspend <person> <days|for-good>  keep someone out of the world\n"
    "       vw_database allow <person>                    let them in again\n"
    "       vw_database things <person>                   list what they put on land\n"
    "       vw_database hide-things <person>              let nobody see any of it\n"
    "       vw_database show-things <person>              show it again\n"
    "       vw_database take-thing <number>               send one thing home to its owner\n"
    "       vw_database models <person>                   list what they imported\n"
    "       vw_database take-model <name>                 remove it and all that looks like it\n"
    "Set VW_DATABASE_FILE to a file that only you can read, or VW_DATABASE. Either holds an\n"
    "address like: host=/run/postgresql dbname=vision_world\n";

void say_version(SchemaUpdate& schema) {
    std::printf("The tables have version %lld, and this program works with %lld\n",
                static_cast<long long>(schema.version()),
                static_cast<long long>(SchemaUpdate::kVersion));
}

void update(Connection& connection, Arguments given) {
    SchemaUpdate schema{connection};
    for (const auto& name : schema.run(given[0])) {
        std::printf("Ran %s\n", name.c_str());
    }
    say_version(schema);
}

void version(Connection& connection, Arguments) {
    SchemaUpdate schema{connection};
    say_version(schema);
}

void reports(Connection& connection, Arguments) {
    for (const auto& filed : ReportShelf{connection}.all()) {
        std::printf("%s\n", vw::storage::ReportPrinter::text_of(filed).c_str());
    }
}

/// Throws std::invalid_argument for anything else than a whole number.
std::uint64_t number_in(std::string_view text) {
    std::uint64_t number = 0;
    const auto* const end = text.data() + text.size();
    const auto read = std::from_chars(text.data(), end, number);
    if (text.empty() || read.ec != std::errc{} || read.ptr != end) {
        throw std::invalid_argument{"This is not a number: " + std::string{text}};
    }
    return number;
}

void close_report(Connection& connection, Arguments given) {
    const auto is_known = ReportShelf{connection}.close(vw::MessageId{number_in(given[0])});
    std::puts(is_known ? "Closed" : "There is no such report");
}

void place(Connection& connection, const auto& order) {
    const auto is_known = OrderShelf{connection}.place(order);
    std::puts(is_known ? "The running server does it within seconds, or when it starts again"
                       : "There is none with this number");
}

void suspend(Connection& connection, Arguments given) {
    constexpr std::uint64_t kMostDays = 36'500;
    vw::land::Term term;
    if (std::string_view{given[1]} != "for-good") {
        const auto days = number_in(given[1]);
        if (days == 0 || days > kMostDays) {
            throw std::invalid_argument{"Between 1 and 36500 days, or for-good"};
        }
        term.until = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now()) +
                     std::chrono::days{days};
    }
    place(connection, vw::land::SuspendPerson{vw::PersonId{number_in(given[0])}, term});
}

void allow(Connection& connection, Arguments given) {
    place(connection, vw::land::SuspendPerson{vw::PersonId{number_in(given[0])}, std::nullopt});
}

void things(Connection& connection, Arguments given) {
    for (const auto& line :
         vw::storage::ThingList{connection}.lines_about(vw::PersonId{number_in(given[0])})) {
        std::printf("%s\n", line.c_str());
    }
}

void models(Connection& connection, Arguments given) {
    for (const auto& line :
         vw::storage::ModelTable{connection}.lines_about(vw::PersonId{number_in(given[0])})) {
        std::printf("%s\n", line.c_str());
    }
}

void take_model(Connection& connection, Arguments given) {
    const auto file = vw::files::FileName::read(given[0]);
    if (!file) {
        throw std::invalid_argument{"A name has 64 letters and digits, as `models` shows them"};
    }
    place(connection, vw::land::TakeModel{*file});
}

void hide_things(Connection& connection, Arguments given) {
    place(connection, vw::land::HideThings{vw::PersonId{number_in(given[0])}, true});
}

void show_things(Connection& connection, Arguments given) {
    place(connection, vw::land::HideThings{vw::PersonId{number_in(given[0])}, false});
}

void take_thing(Connection& connection, Arguments given) {
    place(connection, vw::land::TakeThing{vw::ThingId{number_in(given[0])}});
}

int run(int argc, char** argv) {
    struct Command {
        std::string_view name;
        std::size_t arguments;
        void (*run)(Connection&, Arguments);
    };
    constexpr std::array kCommands{
        Command{"update", 1, update},
        Command{"version", 0, version},
        Command{"reports", 0, reports},
        Command{"close-report", 1, close_report},
        Command{"suspend", 2, suspend},
        Command{"allow", 1, allow},
        Command{"things", 1, things},
        Command{"hide-things", 1, hide_things},
        Command{"show-things", 1, show_things},
        Command{"take-thing", 1, take_thing},
        Command{"models", 1, models},
        Command{"take-model", 1, take_model},
    };
    const Arguments given{argv, static_cast<std::size_t>(argc)};
    const std::string_view name = given.size() > 1 ? given[1] : "";
    const auto* const command = std::ranges::find_if(kCommands, [&](const Command& one) {
        return one.name == name && given.size() == 2 + one.arguments;
    });
    const auto address = vw::storage::DatabaseAddress::from_environment();
    if (command == kCommands.end() || !address) {
        std::fputs(kUsage, stderr);
        return 2;
    }
    Connection connection{*address};
    command->run(connection, given.subspan(2));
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
