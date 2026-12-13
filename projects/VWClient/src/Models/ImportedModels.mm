#include <VWClient/Models/ImportedModels.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Models/PageBlocks.hpp>

#import <Foundation/Foundation.h>

#include <algorithm>
#include <chrono>
#include <exception>
#include <format>
#include <utility>

namespace vw::client {
namespace {

using Clock = std::chrono::steady_clock;

/// The system may empty it when the device gets full, and no backup has it.
std::filesystem::path folder() {
    NSString* caches = NSSearchPathForDirectoriesInDomains(NSCachesDirectory, NSUserDomainMask, YES).firstObject;
    return std::filesystem::path{caches.fileSystemRepresentation} / "Models";
}

/// What the system does not give to things that can be fetched again.
std::uint64_t free_for_others() {
    NSURL* caches = [NSFileManager.defaultManager URLsForDirectory:NSCachesDirectory
                                                         inDomains:NSUserDomainMask].firstObject;
    NSArray<NSURLResourceKey>* keys = @[ NSURLVolumeAvailableCapacityKey, NSURLVolumeAvailableCapacityForOpportunisticUsageKey ];
    NSDictionary<NSURLResourceKey, id>* room = [caches resourceValuesForKeys:keys error:nil];
    const auto all = [room[NSURLVolumeAvailableCapacityKey] unsignedLongLongValue];
    const auto ours = [room[NSURLVolumeAvailableCapacityForOpportunisticUsageKey] unsignedLongLongValue];
    return all > ours ? all - ours : 0;
}

}  // namespace

ImportedModels::ImportedModels(id<MTLDevice> device, std::shared_ptr<FileLink> files)
    : device_(device), link_(std::move(files)), pictures_(device, {.folder = nil, .largest = 1024}) {
    thread_ = std::jthread{[this](const std::stop_token& stop) { run(stop); }};
}

void ImportedModels::want(const std::vector<things::ModelForm>& forms) {
    if (forms.empty()) {
        return;
    }
    const std::scoped_lock lock{mutex_};
    wanted_.insert(wanted_.end(), forms.begin(), forms.end());
    has_wishes_.notify_one();
}

std::vector<ImportedModels::Ready> ImportedModels::take_ready() {
    const std::scoped_lock lock{mutex_};
    return std::exchange(ready_, {});
}

void ImportedModels::run(const std::stop_token& stop) {
    try {
        files_ = std::make_unique<KeptFiles>(link_, folder(), free_for_others());
    } catch (const std::exception& error) {
        StartupLog::write(std::format("Imported models cannot be kept: {}", error.what()));
        return;
    }
    std::vector<things::ModelForm> waiting;
    while (!stop.stop_requested()) {
        {
            // While files are on their way it looks for them a few times a second.
            std::unique_lock lock{mutex_};
            const auto has_more = [this] { return !wanted_.empty(); };
            if (waiting.empty()) {
                has_wishes_.wait(lock, stop, has_more);
            } else {
                has_wishes_.wait_for(lock, stop, std::chrono::milliseconds{100}, has_more);
            }
            waiting.insert(waiting.end(), wanted_.begin(), wanted_.end());
            wanted_.clear();
        }
        const auto now = Clock::now();
        files_->tend(now);
        std::erase_if(waiting, [&](const things::ModelForm& form) {
            @autoreleasepool {
                return is_settled(form, now);
            }
        });
    }
}

bool ImportedModels::is_settled(const things::ModelForm& form, TimePoint now) {
    if (bytes_ > kMostBytes) {
        return true;
    }
    const auto content = files_->find({form.file, form.bytes}, now);
    if (!content) {
        return false;
    }
    const auto file = scan::ModelFile::read(*content);
    if (!file) {
        StartupLog::write("An imported model cannot be read");
        return true;
    }
    if (!has_pages(*file, now)) {
        return false;
    }
    auto model = std::make_shared<const PackedModel>(device_, *file, pictures_);
    bytes_ += model->bytes();
    const std::scoped_lock lock{mutex_};
    ready_.push_back({form, std::move(model)});
    return true;
}

bool ImportedModels::has_pages(const scan::ModelFile& file, TimePoint now) {
    bool has_all = true;
    bool has_new = false;
    for (const auto* page : *file.table().pages()) {
        Sha256::Digest hash{};
        std::ranges::copy(*page->name(), hash.begin());
        const auto name = files::FileName::of(hash);
        if (pictures_.find(name).shelf != VWPeopleNoPicture) {
            continue;
        }
        const auto size = scan::ModelFile::page_bytes(page->side());
        const auto content = files_->find({hash, static_cast<std::uint32_t>(size)}, now);
        if (!content) {
            has_all = false;
            continue;
        }
        static_cast<void>(pictures_.add(name, PageBlocks::texture(device_, *content, page->side(), page->is_color())));
        bytes_ += size;
        has_new = true;
    }
    if (has_new) {
        pictures_.publish();
    }
    return has_all;
}

}  // namespace vw::client
