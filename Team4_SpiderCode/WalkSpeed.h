#pragma once
#include <stdint.h>

// Speed setting scales both the PWM core's commanded slew rate and gait delay.
class WalkSpeed {
    int percent_ = 100;
public:
    int percent() const { return percent_; }
    bool adjust(int delta) {
        int next = percent_ + 5 * delta;
        if (next < 50) next = 50;
        if (next > 200) next = 200;
        bool changed = next != percent_;
        percent_ = next;
        return changed;
    }
    int settleMs() const { return (25000 + percent_ / 2) / percent_; }
    uint32_t slewRate(uint32_t base) const { return (base * uint32_t(percent_) + 50u) / 100u; }
};

class SpeedButtons {
    bool oldUp = false, oldDown = false;
public:
    int update(bool up, bool down) {
        int delta = 0;
        if (up && !down && !oldUp) delta = 1;
        if (down && !up && !oldDown) delta = -1;
        oldUp = up;
        oldDown = down;
        return delta;
    }
};
