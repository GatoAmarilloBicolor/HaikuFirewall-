#ifndef ANOMALY_DETECTOR_H
#define ANOMALY_DETECTOR_H

#include <support/Locker.h>
#include <support/String.h>
#include <os/kernel/OS.h>
#include <map>
#include <vector>
#include <ctime>

class AnomalyDetector {
public:
    static AnomalyDetector* GetInstance();
    ~AnomalyDetector();

    void Start();
    void Stop();
    void ProcessLog(const BString& message);

private:
    AnomalyDetector();
    static AnomalyDetector* fInstance;

    static int32 _AnalyzerThread(void* data);
    void _RunAnalyzer();

    BLocker fLocker;
    thread_id fThreadId;
    volatile bool fRunning;

    // Stores timestamps of recent, interesting events to detect floods.
    std::map<BString, std::vector<time_t>> fEventTimestamps;
};

#endif // ANOMALY_DETECTOR_H
