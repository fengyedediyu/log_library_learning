#include <string>
#include <vector>

// Singleton pattern
class Logger
{
    Logger(const Logger& other) = delete;
    Logger& operator=(const Logger& other) = delete;

public:
    static Logger& getInstance();

    void setMinimunLevel(const std::string& level);
    void setLogPath(const std::string& path);

    //4 ways to log message
    void logDebug(const std::string& message);
    void logInfo(const std::string& message);
    void logWarning(const std::string& message);
    void logError(const std::string& message);

private:
    Logger();

    void logMessage(const std::string& message, size_t level);

    static const std::vector<std::string> levelToString;

    std::string path = "log.txt";
    size_t logLevel = 0;
};
