#include <VWClientCore/Look/LookWords.hpp>

namespace vw::client {

const char* LookWords::title(avatar::LookSlot slot) {
    using enum avatar::LookSlot;
    switch (slot) {
        case Skin: return "Skin";
        case Eyes: return "Eyes";
        case Eyebrows: return "Eyebrows";
        case Hair: return "Hair";
        case Beard: return "Beard";
        case Makeup: return "Make-up";
        case Underwear: return "Underwear";
        case Top: return "Top";
        case Bottom: return "Trousers or skirt";
        case Outfit: return "Outfit";
        case Outerwear: return "Jacket";
        case Socks: return "Socks";
        case Shoes: return "Shoes";
        case Hat: return "Hat";
        case Glasses: return "Glasses";
        case Gloves: return "Gloves";
    }
    return "";
}

const char* LookWords::reach(LookReach reach) {
    switch (reach) {
        case LookReach::OnlyHere: return "Saved on this headset. Others see it as soon as you are connected.";
        case LookReach::Guest: return "Saved on this headset. Others only see it once you have an account.";
        case LookReach::Everyone: return "Everybody sees you as you were last saved.";
        case LookReach::Refused: return "The world did not take this look, so others see you as before.";
    }
    return "";
}

}  // namespace vw::client
