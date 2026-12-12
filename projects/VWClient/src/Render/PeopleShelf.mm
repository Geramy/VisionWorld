#include <VWClient/Render/PeopleShelf.hpp>

#include <VWClient/Debug/StartupLog.hpp>

#import <MetalKit/MetalKit.h>

#include <string>

namespace vw::client {
namespace {

NSArray<NSURL*>* person_files(NSURL* folder) {
    NSArray<NSURL*>* all = [NSFileManager.defaultManager contentsOfDirectoryAtURL:folder
                                                       includingPropertiesForKeys:nil
                                                                          options:0
                                                                            error:nil];
    return [all filteredArrayUsingPredicate:[NSPredicate predicateWithFormat:@"pathExtension == 'vwperson'"]];
}

std::string wrong_format(std::uint32_t version) {
    return ". People files have format " + std::to_string(version) + ", this app needs " +
           std::to_string(PersonFile::kVersion);
}

std::span<const std::byte> bytes_of(NSData* data) {
    return {static_cast<const std::byte*>(data.bytes), data.length};
}

}  // namespace

PeopleShelf::PeopleShelf(id<MTLDevice> device, NSURL* folder) {
    const auto shared = shared_;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
      load(*shared, device, folder);
    });
}

void PeopleShelf::load(Shared& shared, id<MTLDevice> device, NSURL* folder) {
    MTKTextureLoader* loader = [[MTKTextureLoader alloc] initWithDevice:device];
    NSMutableDictionary<NSString*, id<MTLTexture>>* known = [NSMutableDictionary new];
    const auto find = ^id<MTLTexture>(NSString* name) {
      if (known[name] == nil) {
          NSURL* file = [folder URLByAppendingPathComponent:[name stringByAppendingPathExtension:@"ktx"]];
          known[name] = [loader newTextureWithContentsOfURL:file
                                                    options:@{
                                                        MTKTextureLoaderOptionTextureStorageMode :
                                                            @(MTLStorageModePrivate)
                                                    }
                                                      error:nil];
      }
      return known[name];
    };
    for (NSURL* url in person_files(folder)) {
        NSData* data = [NSData dataWithContentsOfURL:url];
        const auto file = PersonFile::read(bytes_of(data));
        if (file) {
            PersonModel model{device, *file, find};
            if (model.is_whole()) {
                shared.models.push_back(std::move(model));
                shared.cast.add(url.lastPathComponent.stringByDeletingPathExtension.UTF8String);
                continue;
            }
        }
        const auto version = PersonFile::version_of(bytes_of(data)).value_or(PersonFile::kVersion);
        StartupLog::write(std::string{"This person cannot be drawn: "} + url.lastPathComponent.UTF8String +
                          (version == PersonFile::kVersion ? "" : wrong_format(version)));
    }
    StartupLog::write(shared.models.empty()
                          ? "No people in this app, so the others are simple figures. See VW_PEOPLE_DIR"
                          : "People to draw: " + std::to_string(shared.models.size()));
    shared.is_ready = true;
}

const std::vector<PersonModel>& PeopleShelf::models() const {
    static const std::vector<PersonModel> kNobody;
    return shared_->is_ready ? shared_->models : kNobody;
}

const PersonModel& PeopleShelf::model_of(PlayerId player) const {
    return shared_->models[shared_->cast.pick(player)];
}

}  // namespace vw::client
