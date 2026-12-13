#pragma once

#include <VWFiles/Bucket/IBucket.hpp>

#include <atomic>
#include <map>
#include <mutex>
#include <string>

namespace vw::files {

/// A bucket that can be away.
class MemoryBucket : public IBucket<MemoryBucket> {
public:
    std::atomic<bool> is_away = false;
    std::atomic<int> questions = 0;

    [[nodiscard]] bool has(const std::string& name) const {
        const std::scoped_lock lock{mutex_};
        return files_.contains(name);
    }
    void spoil(const std::string& name) {
        const std::scoped_lock lock{mutex_};
        files_.at(name).content.back() ^= std::byte{1};
    }
    /// As if it had come then.
    void set_time(const std::string& name, std::chrono::sys_seconds time) {
        const std::scoped_lock lock{mutex_};
        files_.at(name).changed_at = time;
    }

private:
    friend class IBucket<MemoryBucket>;
    /// So few that tests see more than one.
    static constexpr std::size_t kPage = 2;

    struct File {
        ByteBuffer content;
        std::chrono::sys_seconds changed_at;
    };

    void answer() {
        ++questions;
        if (is_away) {
            throw BucketTrouble{"nobody there"};
        }
    }

    void do_put(const std::string& name, ByteView content, const FileHash& hash) {
        answer();
        EXPECT_EQ(Sha256::of(content), hash);
        const std::scoped_lock lock{mutex_};
        files_[name] = {{content.begin(), content.end()},
                        std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now())};
    }
    [[nodiscard]] std::optional<ByteBuffer> do_get(const std::string& name) {
        answer();
        const std::scoped_lock lock{mutex_};
        const auto found = files_.find(name);
        return found != files_.end() ? std::optional{found->second.content} : std::nullopt;
    }
    void do_erase(const std::string& name) {
        answer();
        const std::scoped_lock lock{mutex_};
        files_.erase(name);
    }
    [[nodiscard]] std::vector<BucketEntry> do_list(const std::string& prefix, const std::string& after) {
        answer();
        const std::scoped_lock lock{mutex_};
        std::vector<BucketEntry> page;
        for (auto one = files_.upper_bound(std::max(prefix, after));
             one != files_.end() && one->first.starts_with(prefix) && page.size() < kPage; ++one) {
            page.push_back({one->first, one->second.content.size(), one->second.changed_at});
        }
        return page;
    }

    mutable std::mutex mutex_;
    std::map<std::string, File> files_;
};

}  // namespace vw::files
