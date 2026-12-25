#pragma once

#include <stddef.h>
#include <stdint.h>

namespace Security {

enum Severity { SEVERITY_LOW = 0, SEVERITY_MEDIUM = 1, SEVERITY_HIGH = 2, SEVERITY_CRITICAL = 3 };

struct ScanResult {
    bool isThreat;
    char threatName[64];
    Severity severity;
    int matchOffset;
};

struct SecurityStats {
    int signaturesLoaded;
    int filesScanned;
    int threatsFound;
    int quarantinedFiles;
};

struct QuarantineEntry {
    char originalName[32];
    char quarantineName[32];
    bool active;
};

struct ThreatRecord {
    char filename[32];
    char threatName[64];
    Severity severity;
    bool quarantined;
    int scanCycle;
    bool active;
};

struct Signature {
    char name[64];
    unsigned char pattern[32];
    int patternLength;
    Severity severity;
    bool active;
};

void init();

bool loadSignatures(const char *filename);

ScanResult scanFile(const char *filename);

int scanAll();

void getStats(SecurityStats &stats);

bool isActive();

bool startMonitor();
void stopMonitor();
bool isMonitorActive();

// Keep monitor state in sync when its callback is killed from the shell.
void notifyTaskKilled(int pid);

bool quarantine(const char *filename);
bool isQuarantined(const char *filename);
int listQuarantine(char quarantineFiles[][32], int maxFiles);

void getSeverityBreakdown(int &critical, int &high, int &medium, int &low);

int getRecentThreats(ThreatRecord *buffer, int maxCount);

} // namespace Security