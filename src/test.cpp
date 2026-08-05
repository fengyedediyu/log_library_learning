#include "logger.h"

int main()
{
    Logger& logger = Logger::getInstance();
    logger.setMinimumLevel("WARN");
    logger.setLogPath("out.txt");
    logger.logInfo("Hello, logger!");
    logger.logError("Unknown error occurred.");

    return 0;
}
