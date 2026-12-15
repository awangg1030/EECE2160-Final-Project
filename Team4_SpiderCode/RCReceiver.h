// RCReceiver.h
// Reads the rc_pwm_in capture registers and turns each channel's pulse
// width into a calibrated value from -1.0 to +1.0 (0 = centered).
#pragma once
#include <stdint.h>
#include "MMap.h"

class RCReceiver {
public:
    static const int NUM_CHANNELS = 4;

    struct Calibration {
        int minTicks;       // fully one way   (50 ticks = 1 us)
        int centerTicks;    // centered
        int maxTicks;       // fully the other way
        int deadbandTicks;  // band around center that reads as 0
        bool reverse;       // flip the sign
    };

    explicit RCReceiver(MMap &map);

    void setCalibration(int ch, const Calibration &cal);

    // Call once per loop. Reads every channel and the valid bits in one go.
    void update();

    int   ticks(int ch) const;       // raw high time from the last update()
    float micros(int ch) const;      // same, in microseconds
    bool  valid(int ch) const;       // pulse seen recently AND within 800-2200 us
    float value(int ch) const;       // calibrated -1..+1, 0 if invalid or in deadband

private:
    MMap       &map_;
    Calibration cal_[NUM_CHANNELS];
    int         ticks_[NUM_CHANNELS];
    uint32_t    validBits_;

    static const uint32_t VALID_REG = 4;
    static const int TICKS_LOW  = 800  * 50;
    static const int TICKS_HIGH = 2200 * 50;
};
