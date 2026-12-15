#include <VWClient/Models/ImportedModels.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Models/PageBlocks.hpp>
#include <VWClient/Models/WorldCache.hpp>

#include <algorithm>
#include <chrono>
#include <exception>
#include <format>
#include <utility>

namespace vw::client {
namespace {

using Clock = std::chrono::steady_clock;

}  // namespace

ImportedModels::ImportedModels(id<MTLDevice> device, std::shared_ptr<FileLink> files,
                               std::shared_ptr<loose::ModelMeshBank> meshes)
    : device_(device),
      link_(std::move(files)),
      meshes_(std::move(meshes)),
      pictures_(device, {.folder = nil, .largest = 1024}) {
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

void ImportedModels::let_go(const std::vector<things::ModelForm>& forms) {
    if (forms.empty()) {
        return;
    }
    const std::scoped_lock lock{mutex_};
    left_.insert(left_.end(), forms.begin(), forms.end());
    has_wishes_.notify_one();
}

std::vector<ImportedModels::Ready> ImportedModels::take_ready() {
    const std::scoped_lock lock{mutex_};
    return std::exchange(ready_, {});
}

void ImportedModels::run(const std::stop_token& stop) {
    try {
        files_ = std::make_unique<KeptFiles>(link_, WorldCache::folder("Models"), WorldCache::free_for_others());
    } catch (const std::exception& error) {
        StartupLog::write(std::format("Imported models cannot be kept: {}", error.what()));
        return;
    }
    std::vector<things::ModelForm> waiting;
    while (!stop.stop_requested()) {
        std::vector<things::ModelForm> left;
        {
            // While files are on their way it looks for them a few times a second.
            std::unique_lock lock{mutex_};
            const auto has_more = [this] { return !wanted_.empty() || !left_.empty(); };
            if (waiting.empty()) {
                has_wishes_.wait(lock, stop, has_more);
            } else {
                has_wishes_.wait_for(lock, stop, std::chrono::milliseconds{100}, has_more);
            }
            waiting.insert(waiting.end(), wanted_.begin(), wanted_.end());
            wanted_.clear();
            left.swap(left_);
        }
        forget(left);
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
        return false;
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
    if (meshes_) {
        static_cast<void>(meshes_->put(form.file, *content));
    }
    if (!has_pages(*file, now)) {
        return false;
    }
    auto model = std::make_shared<const PackedModel>(device_, *file, pictures_);
    remember(form, *file, model->bytes());
    const std::scoped_lock lock{mutex_};
    ready_.push_back({form, std::move(model)});
    return true;
}

void ImportedModels::remember(const things::ModelForm& form, const scan::ModelFile& file, std::size_t bytes) {
    const auto [kept, is_new] = kept_.try_emplace(form.file, Kept{.bytes = bytes, .pages = {}});
    if (!is_new) {
        return;
    }
    bytes_ += bytes;
    for (const auto* page : *file.table().pages()) {
        Sha256::Digest hash{};
        std::ranges::copy(*page->name(), hash.begin());
        kept->second.pages.push_back(files::FileName::of(hash));
        ++pages_[kept->second.pages.back()].models;
    }
}

void ImportedModels::forget(const std::vector<things::ModelForm>& forms) {
    bool has_free_pages = false;
    for (const auto& form : forms) {
        const auto kept = kept_.extract(form.file);
        if (kept.empty()) {
            continue;
        }
        bytes_ -= kept.mapped().bytes;
        for (const auto& name : kept.mapped().pages) {
            const auto page = pages_.find(name);
            if (--page->second.models == 0) {
                bytes_ -= page->second.bytes;
                pages_.erase(page);
                pictures_.remove(name);
                has_free_pages = true;
            }
        }
    }
    if (has_free_pages) {
        pictures_.publish();
    }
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
        pages_[name].bytes = size;
        has_new = true;
    }
    if (has_new) {
        pictures_.publish();
    }
    return has_all;
}

}  // namespace vw::client
