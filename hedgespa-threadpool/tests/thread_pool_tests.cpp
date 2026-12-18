#include "thread_pool.hpp"

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

void require(bool ok, const std::string& msg) {
    if (!ok) {
        throw std::runtime_error("test failed: " + msg);
    }
}

void test_task_results() {
    ThreadPool tp(3, 8);
    auto sum = tp.submit([](int a, int b) { return a + b; }, 19, 23);
    require(sum.get() == 42, "future returns task result");
    tp.shutdown();
}

void test_concurrent_execution() {
    constexpr int n = 200;
    ThreadPool tp(4, 16);
    std::atomic<int> done{0};
    std::vector<std::future<void>> fs;
    fs.reserve(n);

    for (int i = 0; i < n; ++i) {
        fs.push_back(tp.submit([&done] {
            done.fetch_add(1, std::memory_order_relaxed);
        }));
    }
    for (auto& f : fs) {
        f.get();
    }
    require(done.load() == n, "all submitted tasks execute exactly once");
    tp.shutdown();
}

void test_exception_propagation() {
    ThreadPool tp(1, 2);
    auto f = tp.submit([]() -> int { throw std::runtime_error("task error"); });
    bool caught = false;
    try {
        (void)f.get();
    } catch (const std::runtime_error&) {
        caught = true;
    }
    require(caught, "task exceptions propagate through future");
    tp.shutdown();
}

void test_shutdown_drains_queued_tasks() {
    constexpr int n = 40;
    ThreadPool tp(2, 4);
    std::atomic<int> done{0};
    for (int i = 0; i < n; ++i) {
        (void)tp.submit([&done] {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            done.fetch_add(1, std::memory_order_relaxed);
        });
    }
    tp.shutdown();
    require(done.load() == n, "shutdown drains accepted tasks before joining");

    bool rejected = false;
    try {
        (void)tp.submit([] {});
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    require(rejected, "submission after shutdown is rejected");
}

void test_invalid_configuration() {
    bool rejected = false;
    try {
        ThreadPool tp(0, 4);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    require(rejected, "zero workers are rejected");
}

}

int main() {
    try {
        test_task_results();
        test_concurrent_execution();
        test_exception_propagation();
        test_shutdown_drains_queued_tasks();
        test_invalid_configuration();
        std::cout << "All thread pool tests passed.\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return EXIT_FAILURE;
    }
}
