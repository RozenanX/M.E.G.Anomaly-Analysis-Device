#include "backroom_step.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
    br_step_detector_t detector;
    br_step_detector_reset(&detector);
    uint32_t steps = 0;
    uint32_t seq = 0;

    for (uint32_t ms = 0; ms < 5000; ms += 40) {
        float phase = (float)(ms % 500u) / 500.0f;
        float magnitude = 1.0f + 0.16f * sinf(phase * 6.2831853f);
        steps += br_step_detector_update(&detector, magnitude, ++seq, ms);
    }
    assert(steps >= 8u && steps <= 12u);
    assert(!br_step_detector_update(&detector, 1.0f, seq, 5040u));
    assert(!br_step_detector_update(&detector, 1.0f, seq + 1u, 5080u));

    puts("backroom_step tests passed");
    return 0;
}
