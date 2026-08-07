#include "logger.h"
#include <iostream>
#include <chrono>
#include <iomanip>
#include <exception>
#include <fstream>
#include <filesystem>

const std::vector<std::string> Logger::levelToString = { "DEBUG", "INFO", "WARN", "ERROR" };

Logger::Logger() : logThread([this]() { logMessageAsync(); })
{
    logFout.open(path, std::ios::app);
}

Logger& Logger::getInstance()
{
    static Logger logger;
    return logger;
}

void Logger::setMinimumLevel(LogLevel level)
{
    logLevel = static_cast<size_t>(level);
}

void Logger::setMaximumFileSize(size_t size)
{
    fileSize = size;
}

void Logger::setLogPath(const std::string& path)
{
    this->path = path;

    modifyPath = true;
}

void Logger::logDebug(const std::string &message)
{
    logMessage(message, LogLevel::debug);
}

void Logger::logInfo(const std::string &message)
{
    logMessage(message, LogLevel::info);
}

void Logger::logWarning(const std::string &message)
{
    logMessage(message, LogLevel::warning);
}

void Logger::logError(const std::string &message)
{
    logMessage(message, LogLevel::error);
}

void Logger::flush()
{
    std::unique_lock<std::mutex> lock(flushMtx);

    logCv.notify_all();

    flushing = true;

    flushCv.wait(lock, [this]()
    {
        return !flushing;
    });
}

Logger::~Logger()
{
    try
    {
        {
            std::lock_guard<std::mutex> lock(logMtx);
            stop = true;
        }

        //flush();

        logCv.notify_all();
        logThread.join();

        logFout.close();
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

void Logger::logMessage(const std::string &message, LogLevel level)
{
    {
        std::lock_guard<std::mutex> lock(logMtx);

        messages.emplace(message, level);
    }

    logCv.notify_one();
}

void Logger::logMessageAsync()
{
    using namespace std::chrono;
    using namespace std::literals;

    namespace fs = std::filesystem;

    static const size_t defaultFlushCount = 30;

    while (true)
    {
        std::queue<LogMessage> q;
        {
            std::unique_lock<std::mutex> lock(logMtx);

            logCv.wait(lock, [this]()
            {
                return !messages.empty() || stop || flushing;
            });

            if (stop && messages.empty()) return;

            q.swap(messages);
        }

        if (modifyPath)
        {
            modifyPath = false;
            logFout.close();
            logFout.open(path, std::ios::app);
        }
        if (!logFout.is_open())
        {
            throw std::runtime_error("cannot open "s.append(path));
            return;
        }

        size_t flushCount = 0;
        while (!q.empty())
        {
            std::string message = q.front().message;
            size_t level = static_cast<size_t>(q.front().level);
            q.pop();

            //Do not log below the logLevel.
            if (level < logLevel)
            {
                continue;
            }

            const auto time = system_clock::now();
            const auto c_time = system_clock::to_time_t(time); // C-style time, accurate to the second.
            const auto duration = duration_cast<milliseconds>(time.time_since_epoch()).count() % 1000; //Compute the fractional part of the time via time_since_epoch. 

            //formatted output
            std::cout << std::put_time(localtime(&c_time), "%F %T") << '.' << std::setfill('0') << std::setw(3) << duration << std::setfill(' ') << ' ' << levelToString[level] << ' ' << message << '\n';
            logFout << std::put_time(localtime(&c_time), "%F %T") << '.' << std::setfill('0') << std::setw(3) << duration << std::setfill(' ') << ' ' << levelToString[level] << ' ' << message << '\n';
        
            flushCount++;
            if (flushCount >= defaultFlushCount)
            {
                std::cout << std::flush;
                logFout << std::flush;
                if (fs::file_size(fs::path(path)) >= fileSize * 1024)
                {
                    logFout.close();
                    rollFiles();
                    logFout.open(path, std::ios::app);
                }
            }
        }

        {
            std::lock_guard<std::mutex> lock(flushMtx);
            flushing = false;
        }

        flushCv.notify_one();
    }
}

void Logger::rollFiles()
{
    using namespace std::literals;
    namespace fs = std::filesystem;

    // detach filename and suffix
    const size_t dotPos = path.find_last_of('.');
    const std::string filename = path.substr(0, dotPos);
    const std::string suffix = path.substr(dotPos);

    // remove "filename.maxFileNumber(.)suffix" first, then rename other files
    if (fileNumber == maxFileNumber)
    {
        std::string deleteFile = filename + "."s + std::to_string(maxFileNumber) + suffix;
        fs::remove(fs::path(deleteFile));
        fileNumber--;
    }

    std::vector<std::string> files;
    files.push_back(path);
    for (size_t i = 1; i <= maxFileNumber; i++)
    {
        files.push_back(filename + "."s + std::to_string(i) + suffix);
    }

    for (size_t i = fileNumber + 1; i > 0; i--)
    {
        fs::rename(fs::path(files[i - 1]), fs::path(files[i]));
    }

    fileNumber++;
}
