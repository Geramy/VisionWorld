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
        case LookReach::OnlyHere: return "Saved. Others see it as soon as you are connected.";
        case LookReach::Guest: return "Saved. Others only see it once you have an account.";
        case LookReach::Everyone: return "Everybody sees you as you were last saved.";
        case LookReach::Refused: return "The world did not take this look, so others see you as before.";
        case LookReach::WithoutSkin: return "Saved, but the world did not take your painted skin.";
    }
    return "";
}

const char* LookWords::title(avatar::LookSlider slider) {
    using enum avatar::LookSlider;
    switch (slider) {
        case Height: return "Height";
        case Masculine: return "Figure";
        case Age: return "Age";
        case Weight: return "Weight";
        case Muscle: return "Muscles";
        case HeadSize: return "Head";
        case NeckLength: return "Neck length";
        case NeckWidth: return "Neck";
        case TorsoLength: return "Upper body";
        case ShoulderWidth: return "Shoulders";
        case ChestSize: return "Chest";
        case BreastSize: return "Breasts";
        case BreastHeight: return "Breast height";
        case Belly: return "Belly";
        case WaistWidth: return "Waist";
        case HipWidth: return "Hips";
        case ButtSize: return "Buttocks";
        case ArmLength: return "Arm length";
        case ArmWidth: return "Arms";
        case HandSize: return "Hands";
        case LegLength: return "Leg length";
        case ThighWidth: return "Thighs";
        case CalfWidth: return "Lower legs";
        case FootSize: return "Feet";
        case FaceWidth: return "Face width";
        case FaceLength: return "Face length";
        case FaceFullness: return "Cheeks";
        case ForeheadHeight: return "Forehead";
        case BrowHeight: return "Eyebrow height";
        case BrowAngle: return "Eyebrow angle";
        case EyeSize: return "Eye size";
        case EyeSpacing: return "Eye distance";
        case EyeHeight: return "Eye height";
        case EyeTilt: return "Eye corners";
        case EyelidFold: return "Eyelids";
        case NoseWidth: return "Nose width";
        case NoseLength: return "Nose length";
        case NoseDepth: return "Nose depth";
        case NoseBridge: return "Bridge of the nose";
        case NoseTip: return "Tip of the nose";
        case NostrilWidth: return "Nostrils";
        case Cheekbones: return "Cheekbones";
        case MouthWidth: return "Mouth width";
        case MouthHeight: return "Mouth height";
        case UpperLip: return "Upper lip";
        case LowerLip: return "Lower lip";
        case JawWidth: return "Jaw";
        case ChinLength: return "Chin length";
        case ChinWidth: return "Chin";
        case ChinDepth: return "Chin depth";
        case EarSize: return "Ear size";
        case EarAngle: return "Ear angle";
    }
    return "";
}

}  // namespace vw::client
