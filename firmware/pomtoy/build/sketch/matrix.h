#line 1 "/home/m/dev/esptoys/firmware/pomtoy/matrix.h"
#pragma once

#include <stdint.h>

void matrix_init();

void matrix_update(
    uint16_t completed_pomodoros,
    uint8_t work_progress_percent);