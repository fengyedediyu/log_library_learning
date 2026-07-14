#include "logger.h"
#include <iostream>
#include <chrono>
#include <iomanip>

Logger::Logger() 
{

}

Logger& Logger::getInstance()
{
    static Logger logger;
    return logger;
}

void Logger::logInfo(const std::string &message)
{
    logMessage(message, "INFO");
}

void Logger::logDebug(const std::string &message)
{
    logMessage(message, "DEBUG");
}

void Logger::logWarning(const std::string &message)
{
    logMessage(message, "WARN");
}

void Logger::logError(const std::string &message)
{
    logMessage(message, "ERROR");
}

void Logger::logMessage(const std::string &message, const std::string &level)
{
    using namespace std::chrono;

    const auto time = system_clock::now();
    const auto c_time = system_clock::to_time_t(time); // C-style time, accurate to the second.
    const auto duration = duration_cast<milliseconds>(time.time_since_epoch()).count() % 1000; //Compute the fractional part of the time via time_since_epoch. 

    //formatted output
    std::cout << std::put_time(localtime(&c_time), "%F %T") << '.' << std::setfill('0') << std::setw(3) << duration << std::setfill(' ') << std::flush << ' ';
    std::cout << level << ' ' << message << std::endl;
}
