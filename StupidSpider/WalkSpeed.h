#pragma once

// Speed setting is a cadence multiplier, not a measured ground speed.
class WalkSpeed {
    int percent_ = 100;
public:
    int percent() const { return percent_; }
    bool adjust(int delta) {
        int next = percent_ + 5 * delta;
        if (next < 50) next = 50;
        if (next > 150) next = 150;
        bool changed = next != percent_;
        percent_ = next;
        return changed;
    }
    int settleMs() const { return (25000 + percent_ / 2) / percent_; }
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
