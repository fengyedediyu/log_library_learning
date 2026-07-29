#include "logger.h"
#include <iostream>
#include <chrono>
#include <iomanip>
#include <exception>
#include <fstream>

const std::vector<std::string> Logger::levelToString = { "DEBUG", "INFO", "WARN", "ERROR" };

Logger::Logger() 
{

}

Logger& Logger::getInstance()
{
    static Logger logger;
    return logger;
}

void Logger::setMinimunLevel(const std::string& level)
{
    for (size_t i = 0; i < levelToString.size(); i++)
    {
        if (level == levelToString[i])
        {
            logLevel = i;
            return;
        }
    }

    std::string errorMessage("Cannot find log level: ");
    errorMessage.append(level);
    throw std::runtime_error(errorMessage.c_str());
}

void Logger::setLogPath(const std::string& path)
{
    this->path = path;
}

void Logger::logDebug(const std::string &message)
{
    logMessage(message, 0);
}

void Logger::logInfo(const std::string &message)
{
    logMessage(message, 1);
}

void Logger::logWarning(const std::string &message)
{
    logMessage(message, 2);
}

void Logger::logError(const std::string &message)
{
    logMessage(message, 3);
}

void Logger::logMessage(const std::string &message, size_t level)
{
    using namespace std::chrono;

    if (level >= levelToString.size())
    {
        throw std::runtime_error("Inner error: log level is out of range.");
        return;
    }

    //Do not log below the logLevel.
    if (level < logLevel)
    {
        return;
    }

    std::ofstream fout;
    fout.open(path.c_str(), std::ios::app);
    if (!fout.is_open())
    {
        throw std::runtime_error("File does not exist or is occupied.");
        return;
    }

    const auto time = system_clock::now();
    const auto c_time = system_clock::to_time_t(time); // C-style time, accurate to the second.
    const auto duration = duration_cast<milliseconds>(time.time_since_epoch()).count() % 1000; //Compute the fractional part of the time via time_since_epoch. 

    //formatted output
    std::cout << std::put_time(localtime(&c_time), "%F %T") << '.' << std::setfill('0') << std::setw(3) << duration << std::setfill(' ') << std::flush << ' ';
    std::cout << levelToString[level] << ' ' << message << std::endl;

    fout << std::put_time(localtime(&c_time), "%F %T") << '.' << std::setfill('0') << std::setw(3) << duration << std::setfill(' ') << std::flush << ' ';
    fout << levelToString[level] << ' ' << message << std::endl;

    fout.close();
}
