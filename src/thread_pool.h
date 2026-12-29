#pragma once

#include <condition_variable>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>
#include <type_traits>
#include <vector>

// A fixed number of threads that take tasks from one shared queue.
// The destructor finishes the tasks that are left and then joins every thread.
class ThreadPool {
public:
    explicit ThreadPool(std::size_t thread_count);
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    // Adds a task. The future gives back its result, or rethrows its exception.
    template <typename Task>
    auto submit(Task task) -> std::future<std::invoke_result_t<Task>> {
        using Result = std::invoke_result_t<Task>;

        // std::function must be copyable and packaged_task is not,
        // so the task is held by a shared_ptr.
        auto packaged = std::make_shared<std::packaged_task<Result()>>(std::move(task));
        auto future = packaged->get_future();
        {
            std::lock_guard lock(mutex_);
            tasks_.push([packaged] { (*packaged)(); });
        }
        task_added_.notify_one();
        return future;
    }

private:
    void work();

    std::mutex mutex_;  // protects tasks_ and stopping_
    std::condition_variable task_added_;
    std::queue<std::function<void()>> tasks_;
    bool stopping_ = false;
    std::vector<std::thread> threads_;
};
