#pragma once

#include <VWLand/Mail/IMailStore.hpp>
#include <VWServer/Chat/ChatRules.hpp>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

namespace vw::server {

/// Works with the messages that wait for people on a thread of its own, one after the
/// other, so that a slow store never holds up the world.
template <typename Store>
class MailRoom {
public:
    using Keeping = typename Store::Keeping;

    struct Posted {
        land::Letter letter;
        Keeping keeping = Keeping::Unreachable;
    };
    struct Filed {
        land::FiledReport report;
        bool is_kept = false;
    };
    struct Fetched {
        PersonId reader{};
        std::vector<land::Mail> mail;
    };

    MailRoom(std::shared_ptr<Store> store, const ChatRules& rules)
        : store_(std::move(store)), rules_(rules), thread_([this] { work(); }) {}

    /// What still waits is not stored. Call finish() first to store it.
    ~MailRoom() {
        {
            const std::scoped_lock lock{mutex_};
            is_stopping_ = true;
        }
        changed_.notify_all();
        thread_.join();
    }
    MailRoom(const MailRoom&) = delete;
    MailRoom& operator=(const MailRoom&) = delete;

    /// Returns false when too many letters wait already. Otherwise it comes back through
    /// take_posted(), in the same order.
    [[nodiscard]] bool post(land::Letter letter) {
        return add_unless_full(Posted{.letter = std::move(letter)});
    }
    /// The same for a report, which comes back through take_filed().
    [[nodiscard]] bool file(land::FiledReport report) {
        return add_unless_full(Filed{.report = std::move(report)});
    }
    /// Gets what waits for someone, which comes through take_fetched().
    void fetch(PersonId reader) { add(reader); }
    void forget(PersonId reader, MessageId message) { add(Read{reader, message}); }
    void finish(const land::SuspensionOrder& order) { add(order); }
    /// For someone who is no more.
    void forget_all_of(PersonId person) { add(Gone{person}); }

    [[nodiscard]] std::vector<Posted> take_posted() { return take(posted_); }
    [[nodiscard]] std::vector<Filed> take_filed() { return take(filed_); }
    [[nodiscard]] std::vector<Fetched> take_fetched() { return take(fetched_); }
    /// What the server has to do. Each comes again and again until finish() is called.
    [[nodiscard]] std::vector<land::SuspensionOrder> take_orders() { return take(orders_); }

    /// Waits until all is done. False when that takes too long.
    [[nodiscard]] bool finish(std::chrono::milliseconds timeout) {
        std::unique_lock lock{mutex_};
        return changed_.wait_for(lock, timeout, [&] { return jobs_.empty() && !is_working_; });
    }

private:
    struct Read {
        PersonId reader{};
        MessageId message{};
    };
    struct Gone {
        PersonId person{};
    };
    using Job = std::variant<Posted, Filed, PersonId, Read, land::SuspensionOrder, Gone>;

    static constexpr std::size_t kMostJobs = 2'000;
    static constexpr std::chrono::milliseconds kPause{500};
    static constexpr std::chrono::minutes kBetweenExpiries{10};

    [[nodiscard]] bool add_unless_full(Job job) {
        {
            const std::scoped_lock lock{mutex_};
            if (jobs_.size() >= kMostJobs) {
                return false;
            }
            jobs_.push_back(std::move(job));
        }
        changed_.notify_all();
        return true;
    }
    void add(Job job) {
        {
            const std::scoped_lock lock{mutex_};
            jobs_.push_back(std::move(job));
        }
        changed_.notify_all();
    }

    template <typename T>
    [[nodiscard]] std::vector<T> take(std::vector<T>& results) {
        const std::scoped_lock lock{mutex_};
        return std::exchange(results, {});
    }

    void work() {
        auto expire_at = std::chrono::steady_clock::now();
        auto look_at = expire_at;
        std::unique_lock lock{mutex_};
        while (true) {
            changed_.wait_until(lock, std::min(expire_at, look_at),
                                [&] { return is_stopping_ || !jobs_.empty(); });
            if (is_stopping_) {
                return;
            }
            is_working_ = true;
            if (const auto now = std::chrono::steady_clock::now(); now >= look_at) {
                lock.unlock();
                auto orders = store_->orders();
                lock.lock();
                orders_ = std::move(orders);
                look_at = now + rules_.time_between_orders;
            } else if (jobs_.empty()) {
                lock.unlock();
                expire();
                lock.lock();
                expire_at = now + kBetweenExpiries;
            } else {
                auto job = std::move(jobs_.front());
                jobs_.pop_front();
                std::visit([&](auto& one) { carry_out(one, lock); }, job);
            }
            is_working_ = false;
            changed_.notify_all();
        }
    }

    /// `lock` is let go while the store works.
    void carry_out(Posted& posted, std::unique_lock<std::mutex>& lock) {
        lock.unlock();
        posted.keeping = store_->keep(posted.letter);
        lock.lock();
        posted_.push_back(std::move(posted));
    }
    void carry_out(Filed& filed, std::unique_lock<std::mutex>& lock) {
        lock.unlock();
        filed.is_kept = store_->file(filed.report);
        lock.lock();
        filed_.push_back(std::move(filed));
    }
    void carry_out(PersonId reader, std::unique_lock<std::mutex>& lock) {
        lock.unlock();
        auto mail = store_->waiting_for(reader);
        lock.lock();
        if (mail) {
            fetched_.push_back({reader, *std::move(mail)});
            return;
        }
        jobs_.push_back(reader);
        changed_.wait_for(lock, kPause, [&] { return is_stopping_; });
    }
    void carry_out(const Read& read, std::unique_lock<std::mutex>& lock) {
        lock.unlock();
        // If it fails the message comes once more on a later visit, and the headset knows it.
        static_cast<void>(store_->forget(read.reader, read.message));
        lock.lock();
    }

    void carry_out(const land::SuspensionOrder& order, std::unique_lock<std::mutex>& lock) {
        lock.unlock();
        store_->finish(order);
        lock.lock();
    }

    void carry_out(const Gone& gone, std::unique_lock<std::mutex>& lock) {
        lock.unlock();
        static_cast<void>(store_->forget_all_of(gone.person));
        lock.lock();
    }

    void expire() {
        const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch());
        const std::chrono::milliseconds longest = rules_.longest_wait;
        static_cast<void>(store_->expire((now - longest).count(), now.count()));
    }

    std::shared_ptr<Store> store_;
    ChatRules rules_;
    std::mutex mutex_;
    std::condition_variable changed_;
    std::deque<Job> jobs_;
    std::vector<Posted> posted_;
    std::vector<Filed> filed_;
    std::vector<Fetched> fetched_;
    std::vector<land::SuspensionOrder> orders_;
    bool is_stopping_ = false;
    bool is_working_ = false;
    /// Last, so that all it uses is there before it starts.
    std::thread thread_;
};

}  // namespace vw::server
