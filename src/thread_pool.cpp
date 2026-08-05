#include "thread_pool.h"
#include <iostream>

ThreadPool::ThreadPool() : expandThread(expand)
{
    for (int i = 0; i < defaultThreadNumber; i++)
    {
        threads.emplace_back(handleTask);
    }
}

void ThreadPool::joinAll()
{
    cv.notify_all();

    for (auto& thread : threads)
    {
        thread.join();
    }
}

ThreadPool::~ThreadPool()
{
    try 
    {
        {
            std::unique_lock<std::mutex> lock(mtx);
            stop = true;
        }

        joinAll();
    }
    catch (const std::exception& e)
    {
        std::cerr << "some error occurred on ThreadPool::~ThreadPool(), info: " << e.what() << std::endl;
    }
    catch (...)
    {
        std::cerr << "unknown error occurred on ThreadPool::~ThreadPool()" << std::endl;
    }
}

void ThreadPool::handleTask()
{
    while (true)
    {
        Task task;

        {
            std::unique_lock<std::mutex> lock(mtx);
            cv.wait(lock, [this]()
            {
                return stop || !tasks.empty();
            });

            if (stop && tasks.empty()) return;

            task = std::move(tasks.front());
            tasks.pop();
        }

        task();
    }
}

void ThreadPool::expand()
{
    {
        std::unique_lock<std::mutex> lock(mtx);
        expandCv.wait(lock, [this]()
        {
            return (tasks.size() >= threads.size() * defaultTaskRatio) || stop;
        });

        if (stop) return;
    }

    for (int i = 0; i < threads.size(); i++)
    {
        threads.emplace_back(handleTask);
    }
    if (threads.empty())
    {
        threads.emplace_back(handleTask);
    }
}

/*
#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <iomanip>
#include <exception>
#include <fstream>
#include <array>

using namespace std;

class Logger
{
public:
    struct LogMessage
    {
        string message;
        size_t level;
    };

    using BufferType = std::vector<LogMessage>;

    Logger() : logBuffer2(1024) {}

    void logMessage1(const std::string& message, size_t level)
    {
        logBuffer1.push_back({ message, level });

        if (logBuffer1.size() >= 1024)
        {
            logMessageAsync1(std::move(logBuffer1));
        }
    }
    void logMessageAsync1(BufferType&& params)
    {
        
    }

    void logMessage2(const std::string& message, size_t level)
    {
        logBuffer2[bufferCount] = { message, level };
        ++bufferCount;

        if (bufferCount >= 1024)
        {
            logMessageAsync2(std::move(logBuffer2), std::move(bufferCount));
            bufferCount = 0;
            logBuffer2.resize(1024);
        }
    }
    void logMessageAsync2(BufferType&& params, size_t&& bufferCount)
    {

    }

    void logMessage3(const std::string& message, size_t level)
    {
        logMessageAsync3(std::move(std::string(message)), std::move(level));
    }
    void logMessageAsync3(std::string&& message, size_t&& level)
    {

    }

    BufferType logBuffer1;
    BufferType logBuffer2;
    size_t bufferCount = 0;
} logger;

int main()
{
#ifndef ONLINE_JUDGE
    FILE* fin;
    freopen_s(&fin, "in.txt", "rb", stdin);
#endif

    clock_t c;

    c = clock();
    
    for (int i = 0; i < 30000; i++)
    {
        logger.logMessage1("message", 0);
    }

    cout << clock() - c << endl;

    c = clock();

    for (int i = 0; i < 30000; i++)
    {
        logger.logMessage2("message", 0);
    }

    cout << clock() - c << endl;

    c = clock();

    for (int i = 0; i < 30000; i++)
    {
        logger.logMessage3("message", 0);
    }

    cout << clock() - c << endl;

    return 0;
}

*/
