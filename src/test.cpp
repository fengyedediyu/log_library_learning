#include "logger.h"

int main()
{
    Logger& logger = Logger::getInstance();
    logger.logInfo("Hello, logger!");
    logger.logError("Unknown error occurred.");

    return 0;
}
