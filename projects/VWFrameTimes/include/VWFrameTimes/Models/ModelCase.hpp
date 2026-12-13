#pragma once

#include <VWFrameTimes/Models/SampleModel.hpp>

#include <string>
#include <vector>

namespace vw::frame_times {

/// Something whose cost ModelTimes measures.
struct ModelCase {
    enum class Where {
        /// One of 4 m whose nearest point is 1.5 m away, all of it in view.
        Near,
        /// Each 1 m large, spread over the view from 3 m away on, with a metre from row to row.
        Rows,
        /// Each 1 m large, anywhere in a square of 32 m on whose edge the viewer stands.
        Square,
        /// So large that it covers the view exactly.
        WholeView,
    };

    /// Cases of one group are drawn in turns and may be compared.
    std::string group;
    std::string name;
    SampleModel::Wishes model;
    Where where = Where::WholeView;
    std::size_t things = 1;
    /// So many models that only look the same, and share the things.
    std::size_t models = 1;
    /// Of a page, in pixels.
    std::size_t page_side = 1024;

    [[nodiscard]] static std::vector<ModelCase> all();
};

}  // namespace vw::frame_times
