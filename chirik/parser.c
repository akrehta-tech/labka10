#include <stdio.h>
#include <string.h>
#include "parser.h"

static int is_valid_time(int h, int m, int s) {
    return (h >= 0 && h <= 23) && (m >= 0 && m <= 59) && (s >= 0 && s <= 59);
}

int load_logs(const char *filename, LogEntry logs[], int max_size, int *skipped) {
    FILE *file = fopen(filename, "r");
    if (!file) return -1;

    char buffer[512];
    int total = 0;
    *skipped = 0;

    while (fgets(buffer, sizeof(buffer), file)) {
        buffer[strcspn(buffer, "\r\n")] = '\0';
        if (buffer[0] == '\0') continue;

        LogEntry item;
        int parsed = sscanf(buffer, "%d:%d:%d %15s %d %127[^\n]",
                            &item.hour, &item.minute, &item.second,
                            item.level, &item.code, item.message);

        if (parsed == 6 && is_valid_time(item.hour, item.minute, item.second)) {
            if (total < max_size) {
                logs[total++] = item;
            }
        } else {
            (*skipped)++;
        }
    }

    fclose(file);
    return total;
}