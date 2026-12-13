#pragma once

#include <VWScanCore/Pack/ModelFile.hpp>

#include <cstddef>
#include <string>
#include <vector>

namespace vw::frame_times {

/// A made-up model with exactly so much of everything, in the file that an import makes.
class SampleModel {
public:
    enum class Shape {
        /// Closed all around, like most things: half of it faces away.
        Ball,
        /// Flat and facing the eye, so that the size of its triangles in pixels is known.
        Sheet,
    };

    enum class Corners {
        /// In the order that TriangleOrder makes.
        Ordered,
        /// Row by row.
        AsMade,
        /// Every triangle has points of its own, as with flat faces all over.
        NotShared,
    };

    struct Wishes {
        Shape shape = Shape::Ball;
        /// About so many in the finest version, in each sheet when there are several.
        std::size_t triangles = 1'000;
        /// Each version has a quarter of the triangles of the one before, like a perfect tool would make them.
        std::size_t versions = 1;
        std::size_t materials = 1;
        /// Pages of colours, spread over the materials. 0 for none.
        std::size_t pages = 0;
        bool has_slopes = false;
        scan::ModelPack::Solidity solidity = scan::ModelPack::Solidity::kSolid;
        /// Sheets behind each other, the furthest drawn first as nothing sorts them.
        std::size_t layers = 1;
        Corners corners = Corners::Ordered;
    };

    explicit SampleModel(const Wishes& wishes);

    /// What goes into the file, for those who name the pages themselves.
    [[nodiscard]] static scan::Model model_of(const Wishes& wishes);
    [[nodiscard]] static scan::ModelPack pack_of(const Wishes& wishes);

    [[nodiscard]] const scan::ModelFile& file() const { return file_; }
    /// What its pages are called in the library, with the colours first and then as many slopes.
    [[nodiscard]] const std::vector<std::string>& pages() const { return pages_; }

private:
    std::vector<std::string> pages_;
    scan::ModelFile file_;
};

}  // namespace vw::frame_times
