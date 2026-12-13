#include <VWShared/Packets/Objects/ModelWire.hpp>

#include <VWShared/Packets/Core/StructPayload.hpp>

#include <algorithm>

namespace vw::packets {

wire::ModelForm ModelWire::write(const things::ModelForm& model) {
    return {model.file, model.bytes, model.triangles, model.made.x, model.made.y, model.made.z};
}

std::optional<things::ModelForm> ModelWire::read(const wire::ModelForm& model) {
    things::ModelForm read{.bytes = model.bytes(),
                           .triangles = model.triangles(),
                           .made = {.x = model.made_x(), .y = model.made_y(), .z = model.made_z()}};
    std::ranges::copy(*model.file(), read.file.begin());
    return read.is_valid() ? std::optional{read} : std::nullopt;
}

ByteBuffer ModelWire::bytes_of(const things::ModelForm& model) {
    ByteBuffer bytes;
    StructPayload<wire::ModelForm>::append(write(model), bytes);
    return bytes;
}

std::optional<things::ModelForm> ModelWire::read_bytes(ByteView bytes) {
    const auto model = StructPayload<wire::ModelForm>::read_exact(bytes);
    return model ? read(*model) : std::nullopt;
}

}  // namespace vw::packets
