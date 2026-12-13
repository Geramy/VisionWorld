#include <VWScanCore/Model/ModelReading.hpp>

namespace vw::scan {

std::string_view words_for(ModelTrouble trouble) {
    switch (trouble) {
        case ModelTrouble::kNone: return "The model is fine.";
        case ModelTrouble::kNotKnown: return "This kind of file cannot be read. Save it as a .glb file.";
        case ModelTrouble::kDamaged: return "The file is damaged.";
        case ModelTrouble::kFileTooLarge: return "The file is too large.";
        case ModelTrouble::kTooManyTriangles: return "The model has too many triangles.";
        case ModelTrouble::kTooManyLevels: return "The model has too many levels of detail.";
        case ModelTrouble::kPictureTooLarge: return "A picture of the model is too large.";
        case ModelTrouble::kTooWide: return "The model is too big.";
        case ModelTrouble::kNothingInside: return "There is no model in the file.";
        case ModelTrouble::kNeedsOtherFiles: return "The model needs other files. Save it as one .glb file.";
        case ModelTrouble::kPacked: return "The model is compressed. Save it again without compression.";
        case ModelTrouble::kNotSupported: return "The model uses something that cannot be read yet.";
    }
    return "The file is damaged.";
}

}  // namespace vw::scan
