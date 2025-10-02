#include "AnomalyDetector.h"
#include "FirewallLogger.h"
#include <os/kernel/OS.h>
#include <regex>

// --- Constants for Anomaly Detection ---
// How many events of the same type must occur...
#define EVENT_THRESHOLD 10
// ...within this time window (in seconds) to be considered an anomaly.
#define TIME_WINDOW 30

AnomalyDetector* AnomalyDetector::fInstance = nullptr;

AnomalyDetector* AnomalyDetector::GetInstance() {
    if (fInstance == nullptr) {
        fInstance = new AnomalyDetector();
    }
    return fInstance;
}

AnomalyDetector::AnomalyDetector()
    : fLocker("AnomalyDetectorLock"),
      fThreadId(-1),
      fRunning(false) {
}

AnomalyDetector::~AnomalyDetector() {
    Stop();
    fInstance = nullptr;
}

void AnomalyDetector::Start() {
    if (fRunning) return;

    fRunning = true;
    fThreadId = spawn_thread(_AnalyzerThread, "anomaly_analyzer", B_NORMAL_PRIORITY, this);
    if (fThreadId >= 0) {
        resume_thread(fThreadId);
    } else {
        fRunning = false;
        FirewallLogger::GetInstance()->Log(LOG_CRITICAL, "Failed to start AnomalyDetector thread.");
    }
}

void AnomalyDetector::Stop() {
    if (!fRunning) return;

    fRunning = false;
    if (fThreadId >= 0) {
        status_t status;
        wait_for_thread(fThreadId, &status);
    }
    fThreadId = -1;
}

void AnomalyDetector::ProcessLog(const BString& message) {
    if (!fRunning) return;

    // We are only interested in "Block" messages for anomaly detection for now.
    if (message.FindFirst("BLOCK") == B_ERROR && message.FindFirst("Blocking") == B_ERROR) {
        return;
    }

    BAutolock locker(fLocker);
    if (!locker.IsLocked()) return;

    // Use a simplified key for event types.
    BString eventKey = "BLOCK"; // Group all block events together.

    fEventTimestamps[eventKey].push_back(time(NULL));
}

int32 AnomalyDetector::_AnalyzerThread(void* data) {
    static_cast<AnomalyDetector*>(data)->_RunAnalyzer();
    return 0;
}

void AnomalyDetector::_RunAnalyzer() {
    while (fRunning) {
        // Check for anomalies every 5 seconds
        snooze(5 * 1000 * 1000);

        BAutolock locker(fLocker);
        if (!locker.IsLocked()) continue;

        time_t now = time(NULL);

        for (auto it = fEventTimestamps.begin(); it != fEventTimestamps.end(); ++it) {
            std::vector<time_t>& timestamps = it->second;

            // Prune old timestamps
            timestamps.erase(std::remove_if(timestamps.begin(), timestamps.end(),
                [now](time_t t) { return (now - t) > TIME_WINDOW; }),
                timestamps.end());

            // Check if threshold is exceeded
            if (timestamps.size() >= EVENT_THRESHOLD) {
                BString warningMsg;
                warningMsg.SetToFormat("Anomaly Detected: %ld '%s' events in the last %d seconds.",
                    timestamps.size(), it->first.String(), TIME_WINDOW);
                FirewallLogger::GetInstance()->Log(LOG_WARNING, warningMsg.String());

                // Clear the timestamps for this event to avoid repeated alerts for the same flood
                timestamps.clear();
            }
        }
    }
}
