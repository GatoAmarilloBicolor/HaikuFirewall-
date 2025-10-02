#include "FirewallLogger.h"
#include "AnomalyDetector.h" // Include the anomaly detector
#include <iostream>
#include <app/Message.h>
#include <support/Autolock.h>
#include <fstream>
#include <ctime>
#include <iomanip>
#include <Path.h>
#include <FindDirectory.h>

FirewallLogger* FirewallLogger::fInstance = nullptr;

// Helper function to get the log file path
std::string GetLogFilePath() {
    BPath path;
    find_directory(B_USER_SETTINGS_DIRECTORY, &path);
    path.Append("firewall.log");
    return BString(path.Path()).String();
}

FirewallLogger* FirewallLogger::GetInstance() {
    if (fInstance == nullptr) {
        fInstance = new FirewallLogger();
    }
    return fInstance;
}

FirewallLogger::FirewallLogger()
    : fLocker("FirewallLoggerLock"),
      fMinLogLevel(LOG_INFO) {
}

FirewallLogger::~FirewallLogger() {
    fInstance = nullptr;
}

void FirewallLogger::Log(LogLevel level, const char* message) {
    if (level < fMinLogLevel)
        return;

    if (!fLocker.Lock())
        return;

    // Get current timestamp
    std::time_t now = std::time(nullptr);
    std::tm* ltm = std::localtime(&now);

    BString logMessage;
    logMessage.SetToFormat("[%04d-%02d-%02d %02d:%02d:%02d] [%s] %s",
        ltm->tm_year + 1900, ltm->tm_mon + 1, ltm->tm_mday,
        ltm->tm_hour, ltm->tm_min, ltm->tm_sec,
        _LevelToString(level), message);

    // Also send the message to the anomaly detector for processing
    AnomalyDetector::GetInstance()->ProcessLog(logMessage);

    // Print to terminal
    if (level >= LOG_ERROR) {
        std::cerr << logMessage.String() << std::endl;
    } else {
        std::cout << logMessage.String() << std::endl;
    }

    // Write to file
    std::ofstream outFile(GetLogFilePath(), std::ios_base::app);
    if (outFile.is_open()) {
        outFile << logMessage.String() << std::endl;
        outFile.close();
    }

    // Store for GUI
    fMessages.push_back(logMessage);
    if (fMessages.size() > 200) { // Keep a reasonable backlog
        fMessages.erase(fMessages.begin());
    }

    // Notify GUI target
    if (fTarget.IsValid()) {
        fTarget.SendMessage(new BMessage(kMsgLogUpdated));
    }

    fLocker.Unlock();
}

void FirewallLogger::SetTarget(BMessenger messenger) {
    fLocker.Lock();
    fTarget = messenger;
    fLocker.Unlock();
}

void FirewallLogger::SetMinLogLevel(LogLevel level) {
    fLocker.Lock();
    fMinLogLevel = level;
    fLocker.Unlock();
}

LogLevel FirewallLogger::GetMinLogLevel() const {
    BAutolock _(fLocker);
    return fMinLogLevel;
}

const std::vector<BString>& FirewallLogger::GetMessages() const {
    // Note: This is not thread-safe for the caller.
    // The caller should lock if iterating. For simplicity, we'll
    // assume the GUI will copy the messages quickly.
    return fMessages;
}

const char* FirewallLogger::_LevelToString(LogLevel level) {
    switch (level) {
        case LOG_DEBUG: return "DEBUG";
        case LOG_INFO: return "INFO";
        case LOG_WARNING: return "WARNING";
        case LOG_ERROR: return "ERROR";
        case LOG_CRITICAL: return "CRITICAL";
        default: return "UNKNOWN";
    }
}
