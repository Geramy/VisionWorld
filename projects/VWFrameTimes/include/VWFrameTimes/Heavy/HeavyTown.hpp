#pragma once

#include <VWClientCore/Things/ThingsMoment.hpp>
#include <VWFrameTimes/Heavy/ServedFiles.hpp>
#include <VWShared/Avatar/AvatarLook.hpp>
#include <VWShared/Things/ModelForm.hpp>

#include <cstddef>
#include <memory>
#include <vector>

namespace vw::frame_times {

/// The town of 25,600 things that the route shows, and the same with much that people brought.
class HeavyTown {
public:
    static constexpr std::size_t kModels = 20;
    /// As many as are shown at once.
    static constexpr std::size_t kSkins = 40;
    static constexpr float kSeenMetres = 256.0F;

    HeavyTown();

    /// 100 things with nearly 50,000 triangles on each square of 32 m.
    [[nodiscard]] const client::ThingsMoment& plain() const { return plain_; }
    /// One thing in ten is an imported one, and the triangles are about as many.
    [[nodiscard]] const client::ThingsMoment& with_models() const { return with_models_; }
    /// Its square lies where one stands.
    [[nodiscard]] const client::ThingsMoment& small() const { return small_; }
    /// Each with another painted skin.
    [[nodiscard]] const std::vector<std::shared_ptr<const avatar::AvatarLook>>& looks() const { return looks_; }
    [[nodiscard]] const ServedFiles& files() const { return files_; }

private:
    [[nodiscard]] static client::ThingsMoment make_small();
    [[nodiscard]] things::ModelForm make_model(std::size_t number);
    [[nodiscard]] std::shared_ptr<const avatar::AvatarLook> make_look(std::size_t number);

    ServedFiles files_;
    client::ThingsMoment plain_;
    client::ThingsMoment with_models_;
    client::ThingsMoment small_;
    std::vector<std::shared_ptr<const avatar::AvatarLook>> looks_;
};

}  // namespace vw::frame_times
