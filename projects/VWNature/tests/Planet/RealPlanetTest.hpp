#pragma once

#include <VWNature/Planet/Places.hpp>
#include <VWShared/Globe/PieceId.hpp>

#include <gtest/gtest.h>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <span>
#include <string>
#include <vector>

namespace vw::nature {

/// The planet that people play on. Its plan is not part of the repository.
class RealPlanetTest : public testing::Test {
protected:
    void SetUp() override {
        file_ = content(std::string{VW_PLANET_DIR} + "/planet.plan");
        if (file_.empty()) {
            GTEST_SKIP() << "There is no planet.plan in " << VW_PLANET_DIR;
        }
    }

    [[nodiscard]] std::span<const std::byte> plan_file() const { return std::as_bytes(std::span{file_}); }

    [[nodiscard]] static std::string content(const std::string& path) {
        std::ifstream file{path, std::ios::binary};
        return {std::istreambuf_iterator<char>{file}, {}};
    }

    [[nodiscard]] static globe::PieceId piece_at(double north, double east, std::uint8_t level) {
        return globe::PieceId::containing(Places::direction_at(north, east), level);
    }

    /// Changes with every bit of them.
    [[nodiscard]] static std::uint64_t digest(const std::vector<float>& heights) {
        std::uint64_t sum = 0xCBF2'9CE4'8422'2325U;
        for (const auto height : heights) {
            sum = (sum ^ std::bit_cast<std::uint32_t>(height)) * 0x0000'0100'0000'01B3U;
        }
        return sum;
    }

private:
    std::string file_;
};

}  // namespace vw::nature
