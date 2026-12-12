#pragma once

#include <CompositorServices/CompositorServices.h>

#ifdef __cplusplus
extern "C" {
#endif

/// Draws the world until the system closes the immersive space. Blocks, so call
/// it on a thread of its own.
void vw_client_run(cp_layer_renderer_t _Nonnull layer_renderer);

#ifdef __cplusplus
}
#endif
