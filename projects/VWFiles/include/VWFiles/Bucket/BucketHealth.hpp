#pragma once

#include <VWFiles/Bucket/BucketTrouble.hpp>

#include <atomic>
#include <functional>
#include <string>

namespace vw::files {

/// Whether the bucket answers, and says so once when that changes. Safe from any thread.
class BucketHealth {
public:
    using Report = std::function<void(const std::string&)>;

    explicit BucketHealth(Report report) : report_(std::move(report)) {}

    [[nodiscard]] bool is_away() const { return is_away_; }

    /// False when `errand` met BucketTrouble.
    template <typename Errand>
    [[nodiscard]] bool attempt(Errand&& errand) {
        try {
            errand();
        } catch (const BucketTrouble& trouble) {
            if (!is_away_.exchange(true)) {
                report_(std::string{"The bucket is away, new files wait on the disk: "} + trouble.what());
            }
            return false;
        }
        if (is_away_.exchange(false)) {
            report_("The bucket answers again");
        }
        return true;
    }

private:
    Report report_;
    std::atomic<bool> is_away_ = false;
};

}  // namespace vw::files
