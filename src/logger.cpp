#include "logger.h"
#include <iostream>
#include <chrono>
#include <iomanip>
#include <exception>
#include <fstream>

const std::vector<std::string> Logger::levelToString = { "DEBUG", "INFO", "WARN", "ERROR" };

Logger::Logger() : logBuffer(maxBufferLength)
{

}

Logger& Logger::getInstance()
{
    static Logger logger;
    return logger;
}

void Logger::setMinimumLevel(const std::string& level)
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

void Logger::flush()
{
    if (!logBuffer.empty())
    {
        enqueueTask();
    }

    threadPool.joinAll();
}

Logger::~Logger()
{
    try
    {
        flush();
    }
    catch (const std::exception& e)
    {
        std::cerr << "some error occurred on Logger::~Logger(), info: " << e.what() << std::endl;
    }
    catch (...)
    {
        std::cerr << "unknown error occurred on Logger::~Logger()" << std::endl;
    }
}

void Logger::logMessage(const std::string &message, size_t level)
{
    // not process output stream anymore, we log them into buffer, until the buffer is full.
    logBuffer[bufferCount] = { message, level };
    ++bufferCount;

    if (bufferCount >= maxBufferLength)
    {
        enqueueTask();
    }
}

// haven't implement rolling log yet, and this function doesn't guarantee thread safety yet.
void Logger::logMessageAsync(const BufferType& messages, size_t bufferCount)
{
    using namespace std::chrono;

    // key problem: how to ensure the safety of file output and console output?
    /*
    static std::ofstream fout;

    fout.open(path.c_str(), std::ios::app);
    //可以在这里等，还是要给fout上一把锁（用条件变量优化？还是用std::promise什么的）

    for (int i = 0; i < bufferCount; i++)
    {
        const std::string& message = messages[0].message;
        size_t level = messages[0].level;

        if (level >= levelToString.size())
        {
            throw std::runtime_error("Inner error: log level is out of range.");
            return;
        }

        //Do not log below the logLevel.
        if (level < logLevel)
        {
            continue;
        }
        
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
    }
    fout.close();
    */
}

void Logger::enqueueTask()
{
    threadPool.enqueue([this](BufferType&& messages, size_t&& bufferCount) {
        logMessageAsync(messages, bufferCount);
    }, std::move(logBuffer), std::move(bufferCount)); // don't ask me how to get this expression, awful this pointer
    
    // reset logBuffer and bufferCount.
    logBuffer.resize(maxBufferLength);
    bufferCount = 0;
}
