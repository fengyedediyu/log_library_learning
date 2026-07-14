#include <string>

// Singleton pattern
class Logger
{
    Logger(const Logger& other) = delete;
    Logger& operator=(const Logger& other) = delete;

public:
    static Logger& getInstance();

    //4 ways to log message
    void logInfo(const std::string& message);
    void logDebug(const std::string& message);
    void logWarning(const std::string& message);
    void logError(const std::string& message);

private:
    Logger();

    void logMessage(const std::string& message, const std::string& level);

    std::string path = "log.txt";
};
