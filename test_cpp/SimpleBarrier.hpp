#pragma once

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>

class SimpleBarrier {
    std::mutex              mtx_;
    std::condition_variable cv_;
    std::atomic<bool>&      any_failed_;
    std::function<void()>   on_complete_;
    const std::size_t       total_;
    std::size_t             arrived_ = 0;
    bool                    released_ = false;

public:
    SimpleBarrier(std::size_t number_of_threads,
                  std::function<void()> on_complete,
                  std::atomic<bool>& fail_flag)
        : total_(number_of_threads), on_complete_(std::move(on_complete)), any_failed_(fail_flag) {}

    void arriveAndWait() {
        std::unique_lock<std::mutex> lock(mtx_);
        ++arrived_;
        if (arrived_ == total_) {
            if (!any_failed_.load(std::memory_order_acquire)){
                on_complete_();
            }
            released_ = true;
            cv_.notify_all();
        } else {
            cv_.wait(lock, [this] {
                return released_ ||
                       any_failed_.load(std::memory_order_relaxed);
            });

            if (!released_)
                cv_.wait(lock, [this] { return released_; });
        }
    }
};