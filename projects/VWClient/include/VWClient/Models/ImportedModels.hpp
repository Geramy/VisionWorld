#pragma once

#include <VWClient/Models/PackedModel.hpp>
#include <VWClient/Render/PictureLibrary.hpp>
#include <VWClientCore/Files/KeptFiles.hpp>
#include <VWLoose/Things/ModelMeshBank.hpp>
#include <VWShared/Things/ModelForm.hpp>

#import <Metal/Metal.h>

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>

namespace vw::client {

/// What people imported, made ready for drawing on a thread of its own: from the disk, or from
/// the server when it is seen for the first time. The thread that draws never waits for it.
class ImportedModels {
public:
    struct Ready {
        things::ModelForm form;
        std::shared_ptr<const PackedModel> model;
    };

    ImportedModels(id<MTLDevice> device, std::shared_ptr<FileLink> files,
                   std::shared_ptr<loose::ModelMeshBank> meshes = {});

    /// Gets it ready, however long that takes.
    void want(const std::vector<things::ModelForm>& forms);
    /// Those that became ready since the last call.
    [[nodiscard]] std::vector<Ready> take_ready();
    /// Nobody needs them any more. Their pictures go unless others have the same.
    void let_go(const std::vector<things::ModelForm>& forms);
    /// The pictures of all of them.
    void bind(id<MTLRenderCommandEncoder> encoder) const { pictures_.bind(encoder); }

private:
    /// Of the memory that a headset has for all of the app. What comes after stays a box until others go.
    static constexpr std::size_t kMostBytes = std::size_t{768} << 20U;

    void run(const std::stop_token& stop);
    /// Makes it ready if it can be. False while a file of it is on its way.
    [[nodiscard]] bool is_settled(const things::ModelForm& form, TimePoint now);
    [[nodiscard]] bool has_pages(const scan::ModelFile& file, TimePoint now);
    void remember(const things::ModelForm& form, const scan::ModelFile& file, std::size_t bytes);
    void forget(const std::vector<things::ModelForm>& forms);

    id<MTLDevice> device_;
    std::shared_ptr<FileLink> link_;
    std::shared_ptr<loose::ModelMeshBank> meshes_;
    PictureLibrary pictures_;
    /// Only for the thread, as are the bytes of all that is ready.
    std::unique_ptr<KeptFiles> files_;
    std::size_t bytes_ = 0;
    struct Page {
        std::size_t bytes = 0;
        std::size_t models = 0;
    };
    std::map<std::string, Page> pages_;
    struct Kept {
        std::size_t bytes = 0;
        std::vector<std::string> pages;
    };
    std::map<Sha256::Digest, Kept> kept_;

    std::mutex mutex_;
    std::condition_variable_any has_wishes_;
    std::vector<things::ModelForm> wanted_;
    std::vector<things::ModelForm> left_;
    std::vector<Ready> ready_;
    /// Last, so it stops before the rest goes away.
    std::jthread thread_;
};

}  // namespace vw::client
