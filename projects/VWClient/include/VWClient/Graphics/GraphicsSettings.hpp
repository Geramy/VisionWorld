#pragma once

#include <VWClientCore/Graphics/GraphicsChoice.hpp>

#include <string>

namespace vw::client {

/// The choice of the player, as the page Graphics keeps it on the device. It may change at any
/// time, and also works as launch arguments: "-GraphicsOwn YES -GraphicsSky 3" has the finest
/// sky. Without "-GraphicsOwn YES" the app chooses.
class GraphicsSettings {
public:
    /// What this device starts with.
    [[nodiscard]] static GraphicsChoice usual();
    /// Ask once for a picture and hand it on, so that all of it is drawn alike.
    [[nodiscard]] static GraphicsChoice now();
    /// The setting that holds the step of a kind.
    [[nodiscard]] static const char* name_of(GraphicsKind kind);
    /// False while the app chooses.
    [[nodiscard]] static bool is_own();
    /// True when the player selected the experimental pure-Loom GPU compute 3D renderer
    /// (via Settings -> Graphics or `-RendererBackend loom`) AND the device supports it.
    [[nodiscard]] static bool use_loom_renderer();
    /// Directory containing `LoomWorldTrace.apple10.metallib`, or empty if unavailable.
    [[nodiscard]] static std::string loom_kernel_folder();
    /// Optional compact 16-byte quantized BVH nodes for Loom (default false = exact 32-byte FP32).
    [[nodiscard]] static bool loom_compact_bvh();
    /// True when the GPU supports hardware raytracing cores and the Loom RT kernels are present.
    [[nodiscard]] static bool loom_hardware_rt_available();
    /// Switchable Hardware RT Support for Loom (default true when available, falls back to software BVH).
    [[nodiscard]] static bool loom_hardware_rt();
};

}  // namespace vw::client
