#pragma once;

#include <string>
#include <vector>
#include <array>
#include "thread_pool.h"

// Singleton pattern
class Logger
{
    // message pattern
    struct LogMessage
    {
        std::string message;
        size_t level;
    };

    using BufferType = std::vector<LogMessage>;

    static const std::vector<std::string> levelToString;
    static const size_t maxBufferLength = 1024;

public:
    static Logger& getInstance();

    void setMinimumLevel(const std::string& level);
    void setLogPath(const std::string& path);

    //4 ways to log message
    void logDebug(const std::string& message);
    void logInfo(const std::string& message);
    void logWarning(const std::string& message);
    void logError(const std::string& message);

    void flush();

    ~Logger();

private:
    Logger();

    Logger(const Logger& other) = delete;
    Logger& operator=(const Logger& other) = delete;

    void logMessage(const std::string& message, size_t level);
    void logMessageAsync(const BufferType& messages, size_t bufferCount);

    void enqueueTask();

    std::string path = "log.txt";
    size_t logLevel = 0;

    ThreadPool threadPool;
    BufferType logBuffer; // buffer between logger and threadPool, store up to maxBufferLength messages at most, always maxBufferLength as the actual size.
    size_t bufferCount = 0; // real size of logBuffer, in order to reduce memory allocation.
};
