#include "logger.h"
#include <iostream>
#include <chrono>
#include <iomanip>
#include <exception>
#include <fstream>
#include <filesystem>
#include <stdarg.h>

const std::vector<std::string> Logger::levelToString = { "DEBUG", "INFO", "WARN", "ERROR" };

Logger::Logger() : logThread([this]() { logMessageAsync(); })
{
    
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
    std::lock_guard<std::mutex> lock(pathMtx);
    this->path = path;
    modifyPath = true;
}

void Logger::flush()
{
    std::unique_lock<std::mutex> lock(flushMtx);

    flushing = true;

    logCv.notify_all();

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

void Logger::logMessageAsync()
{
    using namespace std::chrono;
    using namespace std::literals;

    namespace fs = std::filesystem;

    static const size_t defaultFlushCount = 10;

    std::string path;
    size_t flushCount = 0; //This variable is used to periodically flush the buffer, preventing excessive log loss if the process exits unexpectedly.

    try
    {
        while (true)
        {
            std::queue<LogMessage> q;
            {
                std::unique_lock<std::mutex> lock(logMtx);

                logCv.wait(lock, [this]()
                {
                    return !messages.empty() || stop || flushing;
                });

                if (stop && messages.empty()) 
                {
                    flushing = false;
                    flushCv.notify_one();
                    return;
                }

                q.swap(messages);
            }

            {
                std::lock_guard<std::mutex> lock(pathMtx);
                if (modifyPath)
                {
                    logFout.close();
                    logFout.open(this->path, std::ios::app);
                    modifyPath = false;
                    fileNumber = 0;
                    path = this->path;
                }
            }
            if (!logFout.is_open())
            {
                throw std::runtime_error("cannot find "s.append(path));
                break;
            }
            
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
                if (flushCount >= defaultFlushCount || q.empty())
                {
                    {
                        std::lock_guard<std::mutex> lock(pathMtx);
                        if (modifyPath)
                        {
                            logFout.close();
                            logFout.open(this->path, std::ios::app);
                            modifyPath = false;
                            fileNumber = 0;
                        }

                        path = this->path;
                    }
                    if (!logFout.is_open())
                    {
                        throw std::runtime_error("cannot find "s.append(path));
                        break;
                    }

                    std::cout << std::flush;
                    logFout << std::flush;
                    if (fs::file_size(fs::path(path)) >= fileSize * 1024)
                    {
                        logFout.close();
                        rollFiles(path);
                        logFout.open(path, std::ios::app);
                    }
                    flushCount = 0;
                }
            }

            flushing = false;
            flushCv.notify_one();
        }
    }
    catch (const std::exception& e)
    {
        flushing = false;
        flushCv.notify_one();
        std::cerr << "some error occurred on Logger::logMessageAsync(), info: " << e.what() << std::endl;
    }
    catch (...)
    {
        flushing = false;
        flushCv.notify_one();
        std::cerr << "unknown error occurred on Logger::logMessageAsync()" << std::endl;
    }
}

void Logger::rollFiles(const std::string& path)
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
        
        fileNumber--;
        fs::remove(fs::path(deleteFile));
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
