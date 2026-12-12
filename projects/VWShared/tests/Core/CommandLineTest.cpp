#include <VWShared/Core/CommandLine.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace vw {
namespace {

CommandLine parse(const std::vector<const char*>& arguments) {
    return {arguments, {"host", "port"}};
}

TEST(CommandLineTest, ReadsValuesAndFallsBack) {
    const auto line = parse({"--port", "7000"});
    EXPECT_EQ(line.number<std::uint16_t>("port", 1), 7000);
    EXPECT_EQ(line.text("host", "here"), "here");
}

TEST(CommandLineTest, RefusesWhatItCannotUse) {
    EXPECT_THROW(parse({"--prot", "7000"}), std::invalid_argument);
    EXPECT_THROW(parse({"-"}), std::invalid_argument);
    EXPECT_THROW(parse({"--port"}), std::invalid_argument);
}

TEST(CommandLineTest, RefusesNumbersThatDoNotFit) {
    for (const auto* value : {"70000", "-1", "7a", ""}) {
        const auto line = parse({"--port", value});
        EXPECT_THROW(static_cast<void>(line.number<std::uint16_t>("port", 1)),
                     std::invalid_argument)
            << value;
    }
}

}  // namespace
}  // namespace vw
