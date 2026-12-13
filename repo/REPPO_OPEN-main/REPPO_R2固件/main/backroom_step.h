#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    float slow_g;
    float previous_delta;
    uint32_t last_sample_seq;
    uint32_t last_step_ms;
    bool initialized;
} br_step_detector_t;

void br_step_detector_reset(br_step_detector_t *detector);
uint8_t br_step_detector_update(br_step_detector_t *detector,
                                float acceleration_g, uint32_t sample_seq,
                                uint32_t now_ms);

