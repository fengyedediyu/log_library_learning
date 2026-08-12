#pragma once

#include <string>
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <atomic>
#include <fstream>
#include <cstdio>
#include <condition_variable>

// Singleton pattern
class Logger
{
public:
    //this enum class is designed to avoid the invalid range of level.
    enum class LogLevel
    {
        debug,
        info,
        warning,
        error
    };

    static Logger& getInstance();

    void setMinimumLevel(LogLevel level);
    void setMaximumFileSize(size_t size);
    void setLogPath(const std::string& path);

    //4 ways to log message
    template <typename... Args>
    void logDebug(const char* format, Args... args);
    template <typename... Args>
    void logInfo(const char* format, Args... args);
    template <typename... Args>
    void logWarning(const char* format, Args... args);
    template <typename... Args>
    void logError(const char* format, Args... args);

    void flush();

    ~Logger();

private:
    struct LogMessage
    {
        LogMessage() : message(), level(LogLevel::debug) {}
        LogMessage(const std::string& message, LogLevel level) : message(message), level(level) {}

        std::string message;
        LogLevel level;
    };

    static const std::vector<std::string> levelToString;
    static const size_t maxFileNumber = 5;

    Logger();

    Logger(const Logger& other) = delete;
    Logger& operator=(const Logger& other) = delete;

    template <typename... Args>
    void logMessage(LogLevel level, const char* format, Args... args);
    void logMessageAsync();

    template <typename... Args>
    std::string toFormatString(const char* format, Args... args);

    void rollFiles(const std::string& path);

    std::queue<LogMessage> messages;

    std::atomic<size_t> logLevel = static_cast<size_t>(LogLevel::debug);

    std::atomic<size_t> fileSize = 10240; // KB
    size_t fileNumber = 0;

    std::ofstream logFout;
    std::string path = "log.txt";
    bool modifyPath = true;

    std::atomic<bool> flushing = false;
    bool stop = false;
    
    std::mutex pathMtx;

    std::mutex flushMtx;
    std::condition_variable flushCv;

    std::mutex logMtx;
    std::condition_variable logCv;
    std::thread logThread;
};

template <typename... Args>
void Logger::logDebug(const char* format, Args... args)
{
    logMessage(LogLevel::debug, format, args...);
}

template <typename... Args>
void Logger::logInfo(const char* format, Args... args)
{
    logMessage(LogLevel::info, format, args...);
}

template <typename... Args>
void Logger::logWarning(const char* format, Args... args)
{
    logMessage(LogLevel::warning, format, args...);
}

template <typename... Args>
void Logger::logError(const char* format, Args... args)
{
    logMessage(LogLevel::error, format, args...);
}

template <typename... Args>
void Logger::logMessage(LogLevel level, const char* format, Args... args)
{
    {
        std::lock_guard<std::mutex> lock(logMtx);

        messages.emplace(toFormatString(format, args...), level);
    }

    logCv.notify_one();
}

template <typename... Args>
std::string Logger::toFormatString(const char *format, Args... args)
{
    size_t size = snprintf(NULL, 0, format, args...) + 1;
    std::string text(size, '\0');
    snprintf(&text[0], size, format, args...);
    return text;
}
