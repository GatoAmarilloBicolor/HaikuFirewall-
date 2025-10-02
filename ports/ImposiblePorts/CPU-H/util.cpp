#include "util.h"
#include <stdio.h>

void get_bytes_human_readable(uint64 bytes, BString& output) {
    double value = (double)bytes;
    const char* unit = "Bytes";

    if (value >= 1024.0 * 1024.0 * 1024.0) {
        value /= (1024.0 * 1024.0 * 1024.0);
        unit = "GB";
    } else if (value >= 1024.0 * 1024.0) {
        value /= (1024.0 * 1024.0);
        unit = "MB";
    } else if (value >= 1024.0) {
        value /= 1024.0;
        unit = "KB";
    }
    output.SetToFormat("%.2f %s", value, unit);
}
