#include "security.h"
#include "../filesystem/filesystem.h"
#include "../screen/screen.h"
#include "../task/task.h"

namespace Security {

static int scanCycleNumber = 0;
static bool monitorActive = false;
static int monitorPid = -1;
static bool autoBlockEnabled = true;

static const int MAX_RECENT_THREATS = 3;
static ThreatRecord recentThreats[MAX_RECENT_THREATS];
static int threatRecordIndex = 0;

static const int MAX_QUARANTINE = 16;
static QuarantineEntry quarantineList[MAX_QUARANTINE];
static int quarantineCount = 0;

static const int MAX_SIGNATURES = 64;
static Signature signatures[MAX_SIGNATURES];
static int signatureCount = 0;

static SecurityStats stats = {0, 0, 0, 0};
static bool engineActive = false;

static void logScanResult(const char *filename, bool isThreat, const char *threatName) {

    char logEntry[256];
    int pos = 0;

    int cycle = scanCycleNumber;
    int digits = 0;
    int temp = cycle;
    do {
        digits++;
        temp /= 10;
    } while (temp > 0);

    for (int i = digits - 1; i >= 0; i--) {
        logEntry[pos + i] = '0' + (cycle % 10);
        cycle /= 10;
    }
    pos += digits;

    logEntry[pos++] = '|';

    int i = 0;
    while (filename[i] && pos < 240) {
        logEntry[pos++] = filename[i++];
    }
    logEntry[pos++] = '|';

    if (isThreat) {
        logEntry[pos++] = 'T';
        logEntry[pos++] = 'H';
        logEntry[pos++] = 'R';
        logEntry[pos++] = 'E';
        logEntry[pos++] = 'A';
        logEntry[pos++] = 'T';
    } else {
        logEntry[pos++] = 'C';
        logEntry[pos++] = 'L';
        logEntry[pos++] = 'E';
        logEntry[pos++] = 'A';
        logEntry[pos++] = 'N';
    }
    logEntry[pos++] = '|';

    if (isThreat && threatName) {
        i = 0;
        while (threatName[i] && pos < 250) {
            logEntry[pos++] = threatName[i++];
        }
    }

    logEntry[pos++] = '\n';
    logEntry[pos] = '\0';

    char existingLog[4096];
    int existingSize = 0;

    if (FileSystem::exists("scan.log")) {
        FileSystem::read("scan.log", existingLog, sizeof(existingLog) - 256, existingSize);
    }

    for (i = 0; i < existingSize && i < 4096 - 256; i++) {
    }

    for (int j = 0; j < pos && existingSize + j < 4096; j++) {
        existingLog[existingSize + j] = logEntry[j];
    }

    if (FileSystem::exists("scan.log")) {
        FileSystem::remove("scan.log");
    }
    FileSystem::create("scan.log", existingLog, existingSize + pos);
}

static int my_strcmp(const char *s1, const char *s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(unsigned char *) s1 - *(unsigned char *) s2;
}

static char *my_strncpy(char *dest, const char *src, size_t n) {
    size_t i;
    for (i = 0; i < n && src[i] != '\0'; i++) {
        dest[i] = src[i];
    }
    for (; i < n; i++) {
        dest[i] = '\0';
    }
    return dest;
}

static void recordThreat(const char *filename, const char *threatName, Severity severity, bool wasQuarantined) {

    ThreatRecord &record = recentThreats[threatRecordIndex];

    my_strncpy(record.filename, filename, 31);
    record.filename[31] = '\0';

    my_strncpy(record.threatName, threatName, 63);
    record.threatName[63] = '\0';

    record.severity = severity;
    record.quarantined = wasQuarantined;
    record.scanCycle = scanCycleNumber;
    record.active = true;

    threatRecordIndex = (threatRecordIndex + 1) % MAX_RECENT_THREATS;
}

int getRecentThreats(ThreatRecord *buffer, int maxCount) {
    int count = 0;

    for (int i = 0; i < MAX_RECENT_THREATS && count < maxCount; i++) {
        int idx = (threatRecordIndex - 1 - i + MAX_RECENT_THREATS) % MAX_RECENT_THREATS;
        if (recentThreats[idx].active) {
            buffer[count++] = recentThreats[idx];
        }
    }

    return count;
}

static int hexCharToInt(char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    return -1;
}

static int parseHexPattern(const char *hexStr, unsigned char *bytes, int maxBytes) {
    int len = 0;
    while (*hexStr && len < maxBytes) {
        int high = hexCharToInt(*hexStr++);
        if (high < 0)
            break;

        int low = hexCharToInt(*hexStr++);
        if (low < 0)
            break;

        bytes[len++] = (high << 4) | low;
    }
    return len;
}

static Severity parseSeverity(const char *str) {
    if (my_strcmp(str, "low") == 0)
        return SEVERITY_LOW;
    if (my_strcmp(str, "medium") == 0)
        return SEVERITY_MEDIUM;
    if (my_strcmp(str, "high") == 0)
        return SEVERITY_HIGH;
    if (my_strcmp(str, "critical") == 0)
        return SEVERITY_CRITICAL;
    return SEVERITY_LOW;
}

static size_t my_strlen(const char *str) {
    size_t len = 0;
    while (str[len])
        len++;
    return len;
}

static int searchPattern(const unsigned char *data, int dataLen, const unsigned char *pattern, int patternLen) {
    if (patternLen > dataLen)
        return -1;

    for (int i = 0; i <= dataLen - patternLen; i++) {
        bool match = true;
        for (int j = 0; j < patternLen; j++) {
            if (data[i + j] != pattern[j]) {
                match = false;
                break;
            }
        }
        if (match)
            return i;
    }
    return -1;
}

static void monitorTask() {
    if (!monitorActive) {
        return;
    }

    scanCycleNumber++;

    FileSystem::FileInfo files[64];
    int fileCount = FileSystem::listFiles(files, 64);

    for (int i = 0; i < fileCount; i++) {

        if (my_strcmp(files[i].name, "signatures.db") == 0) {
            continue;
        }

        if (my_strlen(files[i].name) > 5 && files[i].name[0] == 'q' && files[i].name[1] == 'u' &&
            files[i].name[2] == 'a' && files[i].name[3] == 'r' && files[i].name[4] == '.') {
            continue;
        }

        if (my_strcmp(files[i].name, "scan.log") == 0) {
            continue;
        }

        ScanResult result = scanFile(files[i].name);

        logScanResult(files[i].name, result.isThreat, result.isThreat ? result.threatName : nullptr);

        if (result.isThreat && autoBlockEnabled) {

            recordThreat(files[i].name, result.threatName, result.severity, true);

            quarantine(files[i].name);
        }
    }
}

static void initQuarantine() {
    for (int i = 0; i < MAX_QUARANTINE; i++) {
        quarantineList[i].active = false;
    }
    quarantineCount = 0;
}

void init() {
    signatureCount = 0;
    stats.signaturesLoaded = 0;
    stats.filesScanned = 0;
    stats.threatsFound = 0;
    stats.quarantinedFiles = 0;

    for (int i = 0; i < MAX_SIGNATURES; i++) {
        signatures[i].active = false;
    }

    engineActive = false;
    monitorActive = false;
    monitorPid = -1;
    initQuarantine();
}

bool loadSignatures(const char *filename) {

    char buffer[4096];
    int size;

    if (!FileSystem::read(filename, buffer, sizeof(buffer), size)) {
        return false;
    }

    int lineStart = 0;
    signatureCount = 0;

    for (int i = 0; i < size && signatureCount < MAX_SIGNATURES; i++) {
        if (buffer[i] == '\n' || i == size - 1) {

            int lineEnd = (buffer[i] == '\n') ? i : i + 1;

            if (lineStart >= lineEnd || buffer[lineStart] == '#') {
                lineStart = i + 1;
                continue;
            }

            char line[256];
            int lineLen = lineEnd - lineStart;
            if (lineLen >= 256)
                lineLen = 255;

            for (int j = 0; j < lineLen; j++) {
                line[j] = buffer[lineStart + j];
            }
            line[lineLen] = '\0';

            int pipe1 = -1, pipe2 = -1;
            for (int j = 0; j < lineLen; j++) {
                if (line[j] == '|') {
                    if (pipe1 == -1)
                        pipe1 = j;
                    else if (pipe2 == -1) {
                        pipe2 = j;
                        break;
                    }
                }
            }

            if (pipe1 > 0 && pipe2 > pipe1) {

                int nameLen = pipe1;
                if (nameLen >= 64)
                    nameLen = 63;
                my_strncpy(signatures[signatureCount].name, line, nameLen);
                signatures[signatureCount].name[nameLen] = '\0';

                char hexPattern[65];
                int hexLen = pipe2 - pipe1 - 1;
                if (hexLen >= 65)
                    hexLen = 64;
                my_strncpy(hexPattern, line + pipe1 + 1, hexLen);
                hexPattern[hexLen] = '\0';

                signatures[signatureCount].patternLength =
                    parseHexPattern(hexPattern, signatures[signatureCount].pattern, 32);

                signatures[signatureCount].severity = parseSeverity(line + pipe2 + 1);

                signatures[signatureCount].active = true;
                signatureCount++;
            }

            lineStart = i + 1;
        }
    }

    stats.signaturesLoaded = signatureCount;
    engineActive = (signatureCount > 0);

    if (engineActive && !monitorActive) {
        startMonitor();
    }

    return signatureCount > 0;
}

ScanResult scanFile(const char *filename) {
    ScanResult result;
    result.isThreat = false;
    result.threatName[0] = '\0';
    result.severity = SEVERITY_LOW;
    result.matchOffset = -1;

    char fileData[4096];
    int fileSize;

    if (!FileSystem::read(filename, fileData, sizeof(fileData), fileSize)) {
        return result;
    }

    stats.filesScanned++;

    for (int i = 0; i < signatureCount; i++) {
        if (!signatures[i].active)
            continue;

        int offset =
            searchPattern((unsigned char *) fileData, fileSize, signatures[i].pattern, signatures[i].patternLength);

        if (offset >= 0) {

            result.isThreat = true;
            my_strncpy(result.threatName, signatures[i].name, 63);
            result.threatName[63] = '\0';
            result.severity = signatures[i].severity;
            result.matchOffset = offset;
            stats.threatsFound++;
            return result;
        }
    }

    return result;
}

int scanAll() {
    FileSystem::FileInfo files[64];
    int fileCount = FileSystem::listFiles(files, 64);

    int threatsFound = 0;

    for (int i = 0; i < fileCount; i++) {
        ScanResult result = scanFile(files[i].name);
        if (result.isThreat) {
            threatsFound++;
        }
    }

    return threatsFound;
}

void getStats(SecurityStats &outStats) {
    outStats = stats;
}

bool isActive() {
    return engineActive;
}

bool startMonitor() {
    if (monitorActive) {
        return false;
    }

    if (!engineActive) {
        return false;
    }

    int pid = Task::create("security_monitor", monitorTask);
    if (pid <= 0) {
        return false;
    }

    monitorPid = pid;
    monitorActive = true;
    return true;
}

void stopMonitor() {
    monitorActive = false;
    if (monitorPid > 0) {
        Task::kill(monitorPid);
        monitorPid = -1;
    }
}

bool isMonitorActive() {
    return monitorActive;
}

bool quarantine(const char *filename) {
    if (quarantineCount >= MAX_QUARANTINE) {
        return false;
    }

    char buffer[4096];
    int size;

    if (!FileSystem::read(filename, buffer, sizeof(buffer), size)) {
        return false;
    }

    char quarName[32];
    quarName[0] = 'q';
    quarName[1] = 'u';
    quarName[2] = 'a';
    quarName[3] = 'r';
    quarName[4] = '.';

    int num = quarantineCount;
    int digits = 0;
    int temp = num;
    do {
        digits++;
        temp /= 10;
    } while (temp > 0);

    for (int i = digits - 1; i >= 0; i--) {
        quarName[5 + i] = '0' + (num % 10);
        num /= 10;
    }
    quarName[5 + digits] = '\0';

    if (!FileSystem::create(quarName, buffer, size)) {
        return false;
    }

    FileSystem::remove(filename);

    my_strncpy(quarantineList[quarantineCount].originalName, filename, 31);
    quarantineList[quarantineCount].originalName[31] = '\0';

    my_strncpy(quarantineList[quarantineCount].quarantineName, quarName, 31);
    quarantineList[quarantineCount].quarantineName[31] = '\0';

    quarantineList[quarantineCount].active = true;
    quarantineCount++;

    stats.quarantinedFiles++;

    return true;
}

bool isQuarantined(const char *filename) {
    for (int i = 0; i < MAX_QUARANTINE; i++) {
        if (quarantineList[i].active && my_strcmp(quarantineList[i].originalName, filename) == 0) {
            return true;
        }
    }
    return false;
}

int listQuarantine(char quarantineFiles[][32], int maxFiles) {
    int count = 0;

    for (int i = 0; i < MAX_QUARANTINE && count < maxFiles; i++) {
        if (quarantineList[i].active) {
            my_strncpy(quarantineFiles[count], quarantineList[i].originalName, 31);
            quarantineFiles[count][31] = '\0';
            count++;
        }
    }

    return count;
}

void getSeverityBreakdown(int &critical, int &high, int &medium, int &low) {
    critical = 0;
    high = 0;
    medium = 0;
    low = 0;

    for (int i = 0; i < MAX_RECENT_THREATS; i++) {
        if (recentThreats[i].active) {
            switch (recentThreats[i].severity) {
            case SEVERITY_CRITICAL:
                critical++;
                break;
            case SEVERITY_HIGH:
                high++;
                break;
            case SEVERITY_MEDIUM:
                medium++;
                break;
            case SEVERITY_LOW:
                low++;
                break;
            }
        }
    }
}

} // namespace Security