#include <VWScanCore/Model/ReadGlb.hpp>

#include <algorithm>
#include <fstream>
#include <iostream>

namespace {

void describe(const vw::scan::ModelLevel& level) {
    vw::avatar::Vector3 low = level.points.front();
    vw::avatar::Vector3 high = low;
    for (const vw::avatar::Vector3& p : level.points) {
        low = {std::min(low.x, p.x), std::min(low.y, p.y), std::min(low.z, p.z)};
        high = {std::max(high.x, p.x), std::max(high.y, p.y), std::max(high.z, p.z)};
    }
    std::cout << level.corners.size() / 3 << " triangles, " << high.x - low.x << " x " << high.y - low.y
              << " x " << high.z - low.z << " m, pictures " << level.color_picture.size() << " and "
              << level.normal_picture.size() << " bytes\n";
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
    const vw::scan::GlbLimits limits;
    vw::ByteBuffer bytes(limits.file_bytes + 1);
    file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    bytes.resize(static_cast<std::size_t>(file.gcount()));
    const vw::scan::GlbReading reading = vw::scan::read_glb(bytes, limits);
    std::cout << vw::scan::words_for(reading.trouble) << '\n';
    std::ranges::for_each(reading.levels, describe);
    return reading.trouble == vw::scan::GlbTrouble::kNone ? 0 : 1;
}
