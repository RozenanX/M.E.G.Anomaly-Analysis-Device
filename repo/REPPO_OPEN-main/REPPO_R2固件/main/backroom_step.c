#include "backroom_step.h"

#define BR_STEP_THRESHOLD_G 0.115f
#define BR_STEP_MIN_INTERVAL_MS 280u

void br_step_detector_reset(br_step_detector_t *detector)
{
    detector->slow_g = 1.0f;
    detector->previous_delta = 0.0f;
    detector->last_sample_seq = 0u;
    detector->last_step_ms = 0u;
    detector->initialized = false;
}

uint8_t br_step_detector_update(br_step_detector_t *detector,
                                float acceleration_g, uint32_t sample_seq,
                                uint32_t now_ms)
{
    if (sample_seq == detector->last_sample_seq) return 0u;
    detector->last_sample_seq = sample_seq;
    if (acceleration_g < 0.45f || acceleration_g > 2.60f) {
        detector->initialized = false;
        return 0u;
    }
    if (!detector->initialized) {
        detector->slow_g = acceleration_g;
        detector->previous_delta = 0.0f;
        detector->initialized = true;
        return 0u;
    }

    float delta = acceleration_g - detector->slow_g;
    detector->slow_g += (acceleration_g - detector->slow_g) * 0.025f;
    uint8_t step = 0u;
    if (detector->previous_delta <= BR_STEP_THRESHOLD_G &&
        delta > BR_STEP_THRESHOLD_G &&
        now_ms - detector->last_step_ms >= BR_STEP_MIN_INTERVAL_MS) {
        detector->last_step_ms = now_ms;
        step = 1u;
    }
    detector->previous_delta = delta;
    return step;
}
