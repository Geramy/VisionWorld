#pragma once

#include <VWClientCore/Body/PersonFile.hpp>

#include <array>
#include <chrono>
#include <cstdio>
#include <string>

namespace vw::client {

/// What the order of the triangles saves, for the log.
class OrderNote {
public:
    void improve(PersonFile& file) {
        const auto start = std::chrono::steady_clock::now();
        before_ += file.points_per_triangle();
        file.improve_order();
        after_ += file.points_per_triangle();
        seconds_ += std::chrono::steady_clock::now() - start;
        ++files_;
    }

    [[nodiscard]] std::string in_words() const {
        std::array<char, 128> text{};
        std::snprintf(text.data(), text.size(),
                      "Points worked out for each triangle of people: %.2f, and %.2f in the order of the files. "
                      "Sorting took %.0f ms",
                      static_cast<double>(after_ / files_), static_cast<double>(before_ / files_),
                      seconds_.count() * 1000.0);
        return text.data();
    }

private:
    float before_ = 0.0F;
    float after_ = 0.0F;
    float files_ = 0.0F;
    std::chrono::duration<double> seconds_{0};
};

}  // namespace vw::client
