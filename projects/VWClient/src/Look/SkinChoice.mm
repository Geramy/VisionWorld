#import <VWClient/Look/SkinChoice.h>

#include <VWClient/Look/AvatarEditorBridge.hpp>
#include <VWClient/Look/SkinPicture.hpp>
#include <VWClient/Look/SkinShelf.hpp>
#include <VWClient/Render/SkinTailor.hpp>

#import <MetalKit/MetalKit.h>

#include <optional>
#include <string>

using vw::client::SkinPicture;
using vw::client::SkinShelf;
using vw::client::SkinTailor;

namespace {

dispatch_queue_t skin_queue() {
    static const dispatch_queue_t queue = dispatch_queue_create(
        "Chosen skins", dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INITIATED, 0));
    return queue;
}

/// Only for that queue.
SkinTailor& tailor() {
    static auto made = [] {
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        return SkinTailor{device, [device newDefaultLibrary],
                          [NSBundle.mainBundle.resourceURL URLByAppendingPathComponent:@"people"]};
    }();
    return made;
}

NSURL* skin_file(NSString* name) {
    return [NSBundle.mainBundle URLForResource:name withExtension:@"png" subdirectory:@"skins"];
}

}  // namespace

@implementation VWSkinChoice {
    VWAvatarEditor* _editor;
}

- (instancetype)initWithEditor:(VWAvatarEditor*)editor {
    if (self = [super init]) {
        _editor = editor;
    }
    return self;
}

- (void)chooseSkin:(NSURL*)file
     isOfMakeHuman:(BOOL)isOfMakeHuman
        completion:(void (^)(NSString* _Nullable))completion {
    const bool is_allowed = [file startAccessingSecurityScopedResource];
    const auto look = [_editor shownLook];
    dispatch_async(skin_queue(), ^{
      auto chosen = SkinPicture::read(
          file, isOfMakeHuman ? SkinPicture::PaintedOn::MakeHuman : SkinPicture::PaintedOn::Template,
          tailor().canvas());
      if (is_allowed) {
          [file stopAccessingSecurityScopedResource];
      }
      auto* const shelf = SkinShelf::of_this_device();
      const auto pages = chosen.skin != nil && look != nullptr ? tailor().bake(*look, chosen.skin) : std::nullopt;
      const auto name = pages && shelf != nullptr ? shelf->keep(*pages) : std::nullopt;
      if (chosen.skin != nil && !name) {
          chosen.problem = pages ? "There is no room left on this device." : "This person cannot wear a painted skin.";
      }
      NSString* problem = chosen.problem.empty() ? nil : @(chosen.problem.c_str());
      dispatch_async(dispatch_get_main_queue(), ^{
        if (name) {
            [_editor wearPaintedSkin:name];
        }
        completion(problem);
      });
    });
}

- (void)takeSkinOff {
    [_editor wearPaintedSkin:std::nullopt];
}

- (void)templateWithCompletion:(void (^)(NSData* _Nullable))completion {
    const auto look = [_editor shownLook];
    dispatch_async(skin_queue(), ^{
      NSData* file = nil;
      if (look != nullptr) {
          auto& made = tailor();
          MTKTextureLoader* loader = [[MTKTextureLoader alloc] initWithDevice:made.canvas().device()];
          id<MTLTexture> left_out = [loader newTextureWithContentsOfURL:skin_file(@"left_out")
                                                                options:@{MTKTextureLoaderOptionSRGB : @NO}
                                                                  error:nil];
          const auto picture = left_out == nil ? std::nullopt : made.template_of(*look, left_out);
          file = picture ? SkinPicture::png(*picture) : nil;
      }
      dispatch_async(dispatch_get_main_queue(), ^{
        completion(file);
      });
    });
}

- (NSData*)skinGuide {
    return [NSData dataWithContentsOfURL:skin_file(@"guide")];
}

@end
