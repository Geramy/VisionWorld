#pragma once

// Shared by C++ and Metal.

/// The depth of the sky and of what is fixed in the view: 12 km away, when near is 10 cm. A
/// headset shows black where the depth is 0, as if nothing had been drawn there. The
/// simulator does not, so only tools/headset/check_drawing.py notices.
#define VW_FAR_DEPTH (0.1F / 12000.0F)
