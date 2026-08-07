#include "logger.h"
#include <ctime>
#include <iostream>
#include <chrono>
#include <vector>

int main()
{
    using namespace std::literals;
    using namespace std::chrono;

    Logger& logger = Logger::getInstance();
    logger.setMaximumFileSize(1);

    static const size_t itemCount = 100000;

    std::vector<std::string> messages;
    for (size_t i = 0; i < itemCount; i++)
    {
        messages.push_back("This is message "s + std::to_string(i + 1) + ".");
    }
    
    auto c = system_clock::now();
    for (size_t i = 0; i < itemCount; i++)
    {
        logger.logInfo(messages[i]);
    }
    auto res = duration_cast<microseconds>(system_clock::now() - c);

    logger.flush();
    std::cout << static_cast<double>(res.count()) / itemCount << "us" << std::endl;

    logger.flush();
    logger.logInfo("after flushing");
    
    return 0;
}
