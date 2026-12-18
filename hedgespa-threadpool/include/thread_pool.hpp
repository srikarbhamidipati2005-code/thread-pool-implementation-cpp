#pragma once

#include "bounded_blocking_queue.hpp"

#include <cstddef>
#include <future>
#include <functional>
#include <memory>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

class ThreadPool {
public:
    explicit ThreadPool(std::size_t worker_count, std::size_t queue_capacity);
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    ThreadPool(ThreadPool&&) = delete;
    ThreadPool& operator=(ThreadPool&&) = delete;

    template <typename F, typename... Args>
    auto submit(F&& fn, Args&&... args)
        -> std::future<std::invoke_result_t<F, Args...>> {
        using R = std::invoke_result_t<F, Args...>;
        auto task = std::make_shared<std::packaged_task<R()>>(
            std::bind(std::forward<F>(fn), std::forward<Args>(args)...));
        auto res = task->get_future();

        const bool ok = tasks_.push([task] { (*task)(); });
        if (!ok) {
            throw std::runtime_error("cannot submit task: thread pool is shutting down");
        }
        return res;
    }

    void shutdown();

    [[nodiscard]] std::size_t worker_count() const noexcept { return workers_.size(); }

private:
    void worker_loop();

    BoundedBlockingQueue<std::function<void()>> tasks_;
    std::vector<std::thread> workers_;
};
