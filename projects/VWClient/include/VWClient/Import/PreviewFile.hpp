#pragma once

#include <VWClientCore/Import/PreviewModel.hpp>
#include <VWScanCore/Model/Model.hpp>

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <functional>
#include <memory>
#include <string>

namespace vw::client {

/// Reads the one file that the player chose. It stays where it is.
class PreviewFile {
public:
    struct Reading {
        PreviewModel model{};
        /// All that was in it, for the import.
        std::shared_ptr<const scan::Model> source{};
        /// Why it cannot be shown, for the player. Empty when it can.
        std::string problem{};
    };

    /// Takes a while, as the file may have to come from iCloud first, so call it on a thread
    /// that nobody waits for. `on_arrived` is called once the file itself is there.
    [[nodiscard]] static Reading read(NSURL* file, id<MTLDevice> device,
                                      const std::function<void()>& on_arrived);
};

}  // namespace vw::client
