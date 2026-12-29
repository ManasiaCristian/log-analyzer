#include "thread_pool.h"

#include <algorithm>

ThreadPool::ThreadPool(std::size_t thread_count) {
    thread_count = std::max<std::size_t>(1, thread_count);
    threads_.reserve(thread_count);
    for (std::size_t i = 0; i < thread_count; ++i) {
        threads_.emplace_back([this] { work(); });
    }
}

ThreadPool::~ThreadPool() {
    {
        std::lock_guard lock(mutex_);
        stopping_ = true;
    }
    task_added_.notify_all();
    for (auto& thread : threads_) thread.join();
}

void ThreadPool::work() {
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock lock(mutex_);
            task_added_.wait(lock, [this] { return stopping_ || !tasks_.empty(); });
            if (tasks_.empty()) return;  // only possible when the pool is stopping
            task = std::move(tasks_.front());
            tasks_.pop();
        }
        // Run it without holding the lock, so the other threads can keep going.
        task();
    }
}
