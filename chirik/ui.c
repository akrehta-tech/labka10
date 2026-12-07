#include <stdio.h>
#include "ui.h"

void run_menu(LogEntry logs[], int count, int skipped) {
    (void)logs;
    printf("Каркас запущен! Записей: %d, пропущено: %d\n", count, skipped);
}
