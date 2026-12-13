#pragma once

#include "PictureUse.hpp"

#include <VWScanCore/Pack/ModelPack.hpp>

#include <cstddef>
#include <vector>

namespace vw::scan {

/// Collects all pictures of a pack, equal ones once, and paints them on pages.
class PackDesk {
public:
    /// The number of its place. `picture` must outlive this.
    [[nodiscard]] std::size_t add(const Pixels& picture, PictureKind kind, const PictureUse& use);

    struct Painted {
        std::vector<ModelPack::Page> pages;
        /// In the order in which the pictures were added.
        std::vector<ModelPack::Place> places;
        double used_share = 0;
    };
    [[nodiscard]] Painted paint() const;

private:
    struct Order {
        const Pixels* picture;
        PictureKind kind;
        PackPage::Cut cut;
        PictureWish wish;

        bool operator==(const Order&) const = default;
    };

    std::vector<Order> orders_;
};

}  // namespace vw::scan
