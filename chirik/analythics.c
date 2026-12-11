#include <string.h>
#include "analythics.h"

int filter_logs(const LogEntry src[], int src_count, LogEntry dst[], const char *level, int code, int start_h, int end_h) {
    int matched = 0;
    for (int i = 0; i < src_count; i++) {
        if (strcmp(level, "ALL") != 0 && strcmp(src[i].level, level) != 0) continue;
        if (code != -1 && src[i].code != code) continue;
        if (start_h != -1 && (src[i].hour < start_h || src[i].hour > end_h)) continue;
        dst[matched++] = src[i];
    }
    return matched;
}

void calc_hourly_stats(const LogEntry logs[], int count, int info[24], int warn[24], int err[24]) {
    for (int h = 0; h < 24; h++) {
        info[h] = 0;
        warn[h] = 0;
        err[h] = 0;
    }
    for (int i = 0; i < count; i++) {
        int h = logs[i].hour;
        if (h < 0 || h > 23) continue;
        if (strcmp(logs[i].level, "INFO") == 0) info[h]++;
        else if (strcmp(logs[i].level, "WARN") == 0) warn[h]++;
        else if (strcmp(logs[i].level, "ERROR") == 0) err[h]++;
    }
}

int get_top_errors(const LogEntry logs[], int count, ErrorStat top[], int max_top) {
    ErrorStat stats[MAX_LOGS];
    int unique_cnt = 0;

    for (int i = 0; i < count; i++) {
        if (strcmp(logs[i].level, "ERROR") != 0) continue;
        int idx = -1;
        for (int j = 0; j < unique_cnt; j++) {
            if (strcmp(stats[j].message, logs[i].message) == 0) {
                idx = j;
                break;
            }
        }
        if (idx != -1) {
            stats[idx].count++;
        } else if (unique_cnt < MAX_LOGS) {
            strcpy(stats[unique_cnt].message, logs[i].message);
            stats[unique_cnt].count = 1;
            unique_cnt++;
        }
    }

    for (int i = 0; i < unique_cnt - 1; i++) {
        int max_idx = i;
        for (int j = i + 1; j < unique_cnt; j++) {
            if (stats[j].count > stats[max_idx].count) {
                max_idx = j;
            }
        }
        if (max_idx != i) {
            ErrorStat temp = stats[i];
            stats[i] = stats[max_idx];
            stats[max_idx] = temp;
        }
    }

    int limit = (unique_cnt < max_top) ? unique_cnt : max_top;
    for (int i = 0; i < limit; i++) {
        top[i] = stats[i];
    }
    return limit;
}