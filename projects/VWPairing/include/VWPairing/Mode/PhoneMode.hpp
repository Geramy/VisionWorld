#pragma once

namespace vw::pairing {

/// What the phone is for at the moment. A companion never enters the world itself.
enum class PhoneMode { Looking, Player, Companion };

/// What the phone offers with a button. It never does any of it by itself.
enum class PhoneOffer { None, PairGlasses, ContinueOnGlasses, ContinueOnPhone };

}  // namespace vw::pairing
