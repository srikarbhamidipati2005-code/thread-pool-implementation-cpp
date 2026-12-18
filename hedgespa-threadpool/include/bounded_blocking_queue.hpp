#pragma once

#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <optional>
#include <queue>
#include <stdexcept>
#include <utility>

template <typename T>
class BoundedBlockingQueue {
public:
    explicit BoundedBlockingQueue(std::size_t cap) : cap_(cap) {
        if (cap_ == 0) {
            throw std::invalid_argument("queue capacity must be greater than zero");
        }
    }

    BoundedBlockingQueue(const BoundedBlockingQueue&) = delete;
    BoundedBlockingQueue& operator=(const BoundedBlockingQueue&) = delete;

    bool push(T item) {
        std::unique_lock lock(m_);
        cv_push_.wait(lock, [this] { return closed_ || q_.size() < cap_; });
        if (closed_) {
            return false;
        }
        q_.push(std::move(item));
        lock.unlock();
        cv_pop_.notify_one();
        return true;
    }

    std::optional<T> pop() {
        std::unique_lock lock(m_);
        cv_pop_.wait(lock, [this] { return closed_ || !q_.empty(); });
        if (q_.empty()) {
            return std::nullopt;
        }
        T item = std::move(q_.front());
        q_.pop();
        lock.unlock();
        cv_push_.notify_one();
        return item;
    }

    void close() {
        {
            std::lock_guard lock(m_);
            closed_ = true;
        }
        cv_pop_.notify_all();
        cv_push_.notify_all();
    }

private:
    const std::size_t cap_;
    std::queue<T> q_;
    std::mutex m_;
    std::condition_variable cv_pop_;
    std::condition_variable cv_push_;
    bool closed_{false};
};
