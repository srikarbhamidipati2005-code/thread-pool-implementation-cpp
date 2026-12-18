#include "thread_pool.hpp"

#include <stdexcept>

ThreadPool::ThreadPool(std::size_t worker_count, std::size_t queue_capacity)
    : tasks_(queue_capacity) {
    if (worker_count == 0) {
        throw std::invalid_argument("worker count must be greater than zero");
    }

    workers_.reserve(worker_count);
    try {
        for (std::size_t i = 0; i < worker_count; ++i) {
            workers_.emplace_back([this] { worker_loop(); });
        }
    } catch (...) {
        tasks_.close();
        for (auto& w : workers_) {
            if (w.joinable()) {
                w.join();
            }
        }
        throw;
    }
}

ThreadPool::~ThreadPool() {
    shutdown();
}

void ThreadPool::shutdown() {
    tasks_.close();
    for (auto& w : workers_) {
        if (w.joinable()) {
            w.join();
        }
    }
}

void ThreadPool::worker_loop() {
    while (auto task = tasks_.pop()) {
        (*task)();
    }
}
