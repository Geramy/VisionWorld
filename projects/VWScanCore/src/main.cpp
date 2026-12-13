#include <VWScanCore/Model/ModelBox.hpp>
#include <VWScanCore/Model/ModelFormats.hpp>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace {

std::string ending_of(const std::filesystem::path& file) {
    auto ending = file.extension().string();
    ending.erase(0, 1);
    std::ranges::transform(ending, ending.begin(), [](unsigned char c) { return std::tolower(c); });
    return ending;
}

void describe(const vw::scan::Model& model) {
    for (const auto& level : model.levels) {
        const auto size = vw::scan::ModelBox::of(level.points).size();
        std::cout << level.triangles() << " triangles, " << size.x << " x " << size.y << " x " << size.z
                  << " m, " << level.parts.size() << " materials\n";
    }
    std::cout << model.pictures.size() << " pictures, " << model.missing_pictures << " missing"
              << (model.has_skeleton ? ", bones left out" : "") << '\n';
}

}  // namespace

int main(int count, char** words) {
    if (count != 2) {
        std::cerr << "vw_check_model MODEL.glb\n";
        return 2;
    }
    std::ifstream file(words[1], std::ios::binary);
    if (!file) {
        std::cerr << "Cannot open " << words[1] << '\n';
        return 2;
    }
    // One byte more than allowed is enough to see that a file is too large.
    const vw::scan::ModelLimits limits;
    vw::ByteBuffer bytes(limits.file_bytes + 1);
    file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    bytes.resize(static_cast<std::size_t>(file.gcount()));
    const auto reading = vw::scan::ModelFormats::read(bytes, ending_of(words[1]), limits);
    std::cout << vw::scan::words_for(reading.trouble) << '\n';
    if (reading.trouble != vw::scan::ModelTrouble::kNone) {
        return 1;
    }
    describe(reading.model);
    return 0;
}
