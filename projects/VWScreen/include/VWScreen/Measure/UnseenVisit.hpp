#pragma once

#include <VWClientCore/Touch/ScreenShape.hpp>

#import <Metal/Metal.h>

#import <VWClient/App/WorldEngine.h>

#include <vector>

namespace vw::measure {

/// A visit to a world as the Mac app makes it, with a server, land and other people, but drawn into
/// a picture that nobody sees. So it needs no window.
class UnseenVisit {
public:
    struct Plan {
        double seconds = 120.0;
        double pictures_per_second = 60.0;
        /// Walks ahead, and turns all the time, so that it comes to other land.
        bool walks = false;
        /// Where it looks, in degrees from the direction in which every visit begins.
        double looks_left = 0.0;
        double looks_up = 0.0;
        /// The name of a picture of the end, in the Documents folder. Nil for none.
        NSString* picture = nil;
        /// A finger that touches the picture. In order.
        struct Tap {
            double begins_at;
            double ends_at;
            client::ScreenSpot spot;
        };
        std::vector<Tap> taps;
    };

    /// Call the first on the main thread, as it makes the engine that all visits share.
    UnseenVisit(id<MTLDevice> device, id<MTLLibrary> shaders);

    /// Enters, stays and leaves. Not on the main thread, which has to serve its queue meanwhile.
    void run(const Plan& plan) const;

    [[nodiscard]] VWWorldEngine* engine() const { return engine_; }

private:
    id<MTLDevice> device_;
    id<MTLLibrary> shaders_;
    VWWorldEngine* engine_;
};

}  // namespace vw::measure
