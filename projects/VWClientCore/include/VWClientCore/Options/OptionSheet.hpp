#pragma once

#include <VWClientCore/Options/Option.hpp>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// The part of a list of options that is shown at once. A long list is easier to
/// take in, and to hit with the eyes, in short parts with "More" at the end.
class OptionSheet {
public:
    static constexpr std::size_t kMostRows = 6;

    explicit OptionSheet(std::span<const Option> options) : options_(options) {}

    [[nodiscard]] std::span<const Option> shown() const {
        return options_.subspan(first_, std::min(room(), options_.size() - first_));
    }
    [[nodiscard]] bool has_more() const { return first_ + shown().size() < options_.size(); }
    [[nodiscard]] bool has_earlier() const { return first_ > 0; }

    /// The land that the options are about: that of `row`, or of all that are shown.
    [[nodiscard]] std::vector<land::TileSet> pieces(std::optional<std::size_t> row) const {
        const auto all = shown();
        const bool is_one = row && *row < all.size();
        std::vector<land::TileSet> pieces;
        for (const auto& option : is_one ? all.subspan(*row, 1) : all) {
            if (!option.piece.empty()) {
                pieces.push_back(option.piece);
            }
        }
        return pieces;
    }

    void show_more() {
        if (has_more()) {
            first_ += room();
        }
    }
    void show_earlier() { first_ -= std::min(first_, kMostRows - 1); }

private:
    /// "More" takes a row of its own, unless everything fits.
    [[nodiscard]] std::size_t room() const {
        return first_ == 0 && options_.size() <= kMostRows ? kMostRows : kMostRows - 1;
    }

    std::span<const Option> options_;
    std::size_t first_ = 0;
};

}  // namespace vw::client
