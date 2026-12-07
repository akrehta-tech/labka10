#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ui.h"
#include "analythics.h"

static int safe_input_int(const char *msg, int low, int high) {
    char line[64];
    int num;
    while (1) {
        printf("%s", msg);
        if (!fgets(line, sizeof(line), stdin)) return low;
        if (sscanf(line, "%d", &num) == 1 && num >= low && num <= high) {
            return num;
        }
        printf("Некорректный ввод! Введите число от %d до %d.\n", low, high);
    }
}

static void draw_bar(FILE *stream, int val, int max_val) {
    int max_len = 25;
    int len = (max_val > 0) ? (val * max_len / max_val) : 0;
    if (val > 0 && len == 0) len = 1;
    for (int i = 0; i < len; i++) {
        fprintf(stream, "#");
    }
}

static void write_hourly_report(FILE *stream, const LogEntry logs[], int count) {
    int info[24], warn[24], err[24];
    calc_hourly_stats(logs, count, info, warn, err);

    int max_events = 0;
    int worst_hour = -1;
    int max_errors = -1;

    for (int h = 0; h < 24; h++) {
        int sum = info[h] + warn[h] + err[h];
        if (sum > max_events) max_events = sum;
        if (err[h] > max_errors) {
            max_errors = err[h];
            worst_hour = h;
        }
    }

    fprintf(stream, "\nЧас | INFO | WARN | ERROR | Всего | Гистограмма нагрузки\n");
    fprintf(stream, "====+======+======+=======+=======+==========================\n");
    for (int h = 0; h < 24; h++) {
        int sum = info[h] + warn[h] + err[h];
        if (sum == 0) continue;
        fprintf(stream, "%02d  | %-4d | %-4d | %-5d | %-5d | ", h, info[h], warn[h], err[h], sum);
        draw_bar(stream, sum, max_events);
        fprintf(stream, "\n");
    }

    ErrorStat top[5];
    int top_count = get_top_errors(logs, count, top, 5);
    if (worst_hour != -1 && max_errors > 0) {
        fprintf(stream, "\nПик сбоев: %02d:00 (ошибок: %d)", worst_hour, max_errors);
        if (top_count > 0) {
            fprintf(stream, " | Главная проблема: %s", top[0].message);
        }
        fprintf(stream, "\n");
    } else {
        fprintf(stream, "\nКритических ошибок не обнаружено.\n");
    }
}

static void display_top_errors(const LogEntry logs[], int count) {
    ErrorStat top[5];
    int n = get_top_errors(logs, count, top, 5);
    printf("\n╔═══ РЕЙТИНГ ЧАСТЫХ ОШИБОК (ТОП-5) ══════════════╗\n");
    if (n == 0) {
        printf("║ Ошибок уровня ERROR в журнале нет.\n");
    } else {
        for (int i = 0; i < n; i++) {
            printf("║ #%d: %s — %d раз(а)\n", i + 1, top[i].message, top[i].count);
        }
    }
    printf("╚════════════════════════════════════════════════╝\n");
}

static void display_filtered_logs(const LogEntry logs[], int count) {
    printf("\nФильтр по уровню: 1 - ВСЕ, 2 - INFO, 3 - WARN, 4 - ERROR\n");
    int choice = safe_input_int("Ваш выбор: ", 1, 4);
    const char *lvl_names[] = {"ALL", "INFO", "WARN", "ERROR"};

    int code = safe_input_int("Введите код ошибки (или -1 для пропуска): ", -1, 999);
    int h_start = safe_input_int("Начальный час 0..23 (или -1 для пропуска): ", -1, 23);
    int h_end = 23;
    if (h_start != -1) {
        h_end = safe_input_int("Конечный час 0..23: ", h_start, 23);
    }

    LogEntry result[MAX_LOGS];
    int found = filter_logs(logs, count, result, lvl_names[choice - 1], code, h_start, h_end);

    printf("\nНайдено совпадений: %d\n", found);
    for (int i = 0; i < found; i++) {
        printf("[%02d:%02d:%02d] %-5s (код %d): %s\n",
               result[i].hour, result[i].minute, result[i].second,
               result[i].level, result[i].code, result[i].message);
    }
}

static void export_report(const LogEntry logs[], int count, int skipped) {
    FILE *fp = fopen("summary.txt", "w");
    if (!fp) {
        printf("Ошибка создания файла summary.txt!\n");
        return;
    }
    fprintf(fp, "ИТОГОВЫЙ ОТЧЕТ ПО ЖУРНАЛУ (валидных: %d, пропущено: %d)\n", count, skipped);
    write_hourly_report(fp, logs, count);

    ErrorStat top[5];
    int n = get_top_errors(logs, count, top, 5);
    fprintf(fp, "\nСПИСОК ЧАСТЫХ СБОЕВ:\n");
    for (int i = 0; i < n; i++) {
        fprintf(fp, "%d) %s (%d)\n", i + 1, top[i].message, top[i].count);
    }
    fclose(fp);
    printf("\nСводка успешно записана в summary.txt!\n");
}

void run_menu(LogEntry logs[], int count, int skipped) {
    while (1) {
        printf("\n╔════════════════════════════════════════════════╗\n");
        printf("║  МОНИТОРИНГ СЕРВЕРА (записей: %-3d | битых: %-2d) ║\n", count, skipped);
        printf("╠════════════════════════════════════════════════╣\n");
        printf("║  1. Почасовая статистика и пик нагрузки        ║\n");
        printf("║  2. Топ-5 частых сбоев                         ║\n");
        printf("║  3. Поиск и фильтрация записей                 ║\n");
        printf("║  4. Выгрузить отчет в summary.txt              ║\n");
        printf("║  0. Завершить работу                           ║\n");
        printf("╚════════════════════════════════════════════════╝\n");

        int cmd = safe_input_int("Выберите действие: ", 0, 4);
        switch (cmd) {
            case 1: write_hourly_report(stdout, logs, count); break;
            case 2: display_top_errors(logs, count); break;
            case 3: display_filtered_logs(logs, count); break;
            case 4: export_report(logs, count, skipped); break;
            case 0: printf("Работа завершена.\n"); return;
        }
    }
}
