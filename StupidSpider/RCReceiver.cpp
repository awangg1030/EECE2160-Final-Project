// RCReceiver.cpp
#include "RCReceiver.h"

#ifndef RC_PWM_IN_BASE
#error "RC_PWM_IN_BASE is not in hps_0.h yet: regenerate hps_0.h from the new bitstream (task B6)"
#endif

RCReceiver::RCReceiver(MMap &map) : map_(map), validBits_(0) {
    for (int ch = 0; ch < NUM_CHANNELS; ch++) {
        cal_[ch]   = {50000, 75000, 100000, 500, false};   // nominal 1.0/1.5/2.0 ms
        ticks_[ch] = 0;
    }
}

void RCReceiver::setCalibration(int ch, const Calibration &cal) {
    if (ch >= 0 && ch < NUM_CHANNELS) cal_[ch] = cal;
}

void RCReceiver::update() {
    for (int ch = 0; ch < NUM_CHANNELS; ch++)
        ticks_[ch] = (int)map_.Reg32_Read(RC_PWM_IN_BASE, ch);   // registers 0-3: high time
    validBits_ = map_.Reg32_Read(RC_PWM_IN_BASE, VALID_REG);    // register 4: valid bits
}

int RCReceiver::ticks(int ch) const {
    return (ch >= 0 && ch < NUM_CHANNELS) ? ticks_[ch] : 0;
}

float RCReceiver::micros(int ch) const {
    return ticks(ch) / 50.0f;
}

bool RCReceiver::valid(int ch) const {
    if (ch < 0 || ch >= NUM_CHANNELS) return false;
    int t = ticks_[ch];
    return (validBits_ & (1u << ch)) && t >= TICKS_LOW && t <= TICKS_HIGH;
}

float RCReceiver::value(int ch) const {
    if (!valid(ch)) return 0.0f;
    const Calibration &c = cal_[ch];

    int d = ticks_[ch] - c.centerTicks;
    if (d > -c.deadbandTicks && d < c.deadbandTicks) return 0.0f;

    // Scale each side of center separately, so an off-center center still gives 0
    float v = (d > 0) ? d / float(c.maxTicks - c.centerTicks)
                      : d / float(c.centerTicks - c.minTicks);
    if (c.reverse) v = -v;
    if (v >  1.0f) v =  1.0f;
    if (v < -1.0f) v = -1.0f;
    return v;
}
