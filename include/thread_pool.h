#pragma once;

#include <vector>
#include <queue>
#include <thread>
#include <future>
#include <mutex>

// thread pool, handle numerous tasks.
class ThreadPool
{
    using Task = std::packaged_task<void()>;

    static const size_t defaultThreadNumber = 16;
    static const size_t defaultTaskRatio = 4; // this number means the number of tasks that one thread can handle.
    static const size_t maxThreadNumber = 1024;

public:
    ThreadPool();

    template <typename FuncPtr, typename... Args>
    auto enqueue(FuncPtr&& func, Args&&... args) -> std::future<typename std::result_of<FuncPtr(Args...)>::type>;

    void joinAll();

    ~ThreadPool();

private:
    void handleTask();

    void expand(); // increase the number of thread if needed.

    std::thread expandThread;
    std::condition_variable expandCv;

    std::vector<std::thread> threads;
    std::queue<Task> tasks;
    std::mutex mtx;
    std::condition_variable cv;
    bool stop = false; // to ensure the safety when calling member function after calling destructor.
};

#include <functional>
#include <memory>
#include <exception>

template <typename FuncPtr, typename... Args>
inline auto ThreadPool::enqueue(FuncPtr&& func, Args &&...args) -> std::future<typename std::result_of<FuncPtr(Args...)>::type>
{
    using return_type = typename std::result_of<FuncPtr(Args...)>::type;
    
    auto task = std::make_shared<std::packaged_task<return_type()>>(std::bind(std::forward<FuncPtr>(func), std::forward<Args>(args...)));
    std::future<return_type> result = task->get_future();

    {
        std::unique_lock<mutex> lock(mtx);
        if (stop) throw runtime_error("Enqueue on stopped ThreadPool");

        if (tasks.size() >= threads.size() * defaultTaskRatio)
        {
            expandCv.notify_one();
        }
        tasks.emplace([task]()
        {
            (*task)();
        });
    }

    cv.notify_one();

    return result;
}
