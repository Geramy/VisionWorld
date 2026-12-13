#pragma once

#include <VWClientCore/Options/OptionBoard.hpp>
#include <VWClientCore/View/HeadPose.hpp>
#include <VWClientCore/View/PlateCover.hpp>

#include <cstddef>

namespace vw::client {

/// Hangs options on the free side of a thing: not over the buttons or the map, and not far
/// to the side of the view. While the thing moves they change sides only when they must.
class BoardPlace {
public:
    struct Thing {
        /// From the eyes to its middle.
        Ray look;
        float metres_away = 0.0F;
        float half_width = 0.0F;
    };

    [[nodiscard]] OptionBoard hang(const Thing& thing, const OptionLook& shown,
                                   const HeadPose& head, const PlateCover& hung, const BoardFit& fit = {});

private:
    OptionBoard::Side side_ = OptionBoard::Side::Right;
};

}  // namespace vw::client
