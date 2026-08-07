#pragma once

#include <string>
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <fstream>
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
    void logDebug(const std::string& message);
    void logInfo(const std::string& message);
    void logWarning(const std::string& message);
    void logError(const std::string& message);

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

    void logMessage(const std::string& message, LogLevel level);
    void logMessageAsync();

    void rollFiles();

    std::queue<LogMessage> messages;

    size_t logLevel = static_cast<size_t>(LogLevel::debug);

    size_t fileSize = 10240; // KB
    size_t fileNumber = 0;

    std::ofstream logFout;
    std::string path = "log.txt";
    bool modifyPath = false;

    bool flushing = false;
    bool stop = false;
    
    std::mutex flushMtx;
    std::condition_variable flushCv;

    std::mutex logMtx;
    std::condition_variable logCv;
    std::thread logThread;
};
