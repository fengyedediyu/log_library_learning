#include "logger.h"
#include <ctime>
#include <iostream>
#include <chrono>
#include <vector>

const size_t itemCount = 1250;
std::atomic<size_t> totalCount;

bool terminateTest = false;

void threadHandler(int id)
{
    using namespace std::literals;
    using namespace std::chrono;

    Logger& logger = Logger::getInstance();

    auto c = system_clock::now();
    for (size_t i = 0; i < itemCount; i++)
    {
        logger.logInfo("%s %.0lf from %d.", ">", static_cast<double>(i), id);
    }
    auto time = duration_cast<microseconds>(system_clock::now() - c);

    totalCount += time.count();
}

int main()
{
    using namespace std::literals;
    using namespace std::chrono;

    Logger& logger = Logger::getInstance();

    static const size_t threadCount = 8;
    logger.setMaximumFileSize(20);

    std::vector<std::thread> threads;
    for (size_t i = 0; i < threadCount; i++)
    {
        threads.emplace_back(threadHandler, i);
    }

    for (auto& thread : threads)
    {
        thread.join();
    }

    if (!terminateTest)
    {
        logger.flush();
        std::cout << "Total: " << totalCount << "us" << std::endl;
        std::cout << "Each: " << static_cast<double>(totalCount) / (itemCount * threadCount) << "us" << std::endl;
    }
    else
    {
        std::terminate();
    }

    return 0;
}
