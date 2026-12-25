#pragma once

// Pure byte-pattern helpers shared by the kernel scanner and host tests.
// A zero-length or malformed pattern never matches anything.
namespace SecurityScan {

inline int hexValue(char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    return -1;
}

inline int parseHexPattern(const char *hexStr, unsigned char *bytes, int maxBytes) {
    if (!hexStr || !bytes || maxBytes <= 0)
        return 0;
    int len = 0;
    while (*hexStr && len < maxBytes) {
        int high = hexValue(*hexStr++);
        int low = hexValue(*hexStr);
        if (high < 0 || low < 0)
            return 0;
        hexStr++;
        bytes[len++] = static_cast<unsigned char>((high << 4) | low);
    }
    if (*hexStr != '\0')
        return 0;
    return len;
}

inline int searchPattern(const unsigned char *data, int dataLen, const unsigned char *pattern, int patternLen) {
    if (!data || !pattern || patternLen <= 0 || dataLen <= 0 || patternLen > dataLen)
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

} // namespace SecurityScan
