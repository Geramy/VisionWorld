#pragma once

#include <VWClientCore/Files/FileLink.hpp>
#include <VWShared/Things/ModelForm.hpp>

#include <vector>

namespace vw::bot {

/// A wooden table, as the app would have made it from somebody's file.
struct SampleTable {
    /// That of the model comes last.
    std::vector<client::FileLink::Sending> files;
    things::ModelForm form{};

    [[nodiscard]] static SampleTable make();
};

}  // namespace vw::bot
