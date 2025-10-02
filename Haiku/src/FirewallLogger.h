#ifndef FIREWALL_LOGGER_H
#define FIREWALL_LOGGER_H

#include <support/Locker.h>
#include <support/String.h>
#include <vector>
#include <app/Messenger.h>
#include <fstream> // For file logging
#include <ctime>   // For timestamp
#include <iomanip> // For timestamp formatting
#include <Path.h>
#include <FindDirectory.h>

const uint32 kMsgLogUpdated = 'logu';

enum LogLevel {
    LOG_DEBUG,
    LOG_INFO,
    LOG_WARNING,
    LOG_ERROR,
    LOG_CRITICAL
};

class FirewallLogger {
public:
    static FirewallLogger* GetInstance();
    ~FirewallLogger();

    void Log(LogLevel level, const char* message);
    void SetTarget(BMessenger messenger);
    void SetMinLogLevel(LogLevel level);
    LogLevel GetMinLogLevel() const;

    const std::vector<BString>& GetMessages() const;

private:
    FirewallLogger();
    static FirewallLogger* fInstance;
    mutable BLocker fLocker;
    std::vector<BString> fMessages;
    BMessenger fTarget;
    LogLevel fMinLogLevel;

    const char* _LevelToString(LogLevel level);
};

#endif // FIREWALL_LOGGER_H
