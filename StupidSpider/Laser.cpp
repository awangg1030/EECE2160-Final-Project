// Laser.cpp
#include "Laser.h"
#include <cmath>
#include <unistd.h>

#ifndef LASER_PIO_BASE
#error "LASER_PIO_BASE is not in hps_0.h yet: regenerate hps_0.h from the new bitstream (task B6)"
#endif
#ifndef PWM18_BASE
#error "PWM18_BASE is not in hps_0.h yet: regenerate hps_0.h from the new bitstream (task B6)"
#endif

Laser::Laser(MMap &map, int motorId, float maxDeg, float trimDeg, uint32_t slewSpeed)
    : map_(map), servo_(map, motorId, maxDeg + std::fabs(trimDeg)),
      maxDeg_(maxDeg), trimDeg_(trimDeg),
      target_(0), smoothed_(0), current_(0), stopped_(false), beamOn_(false) {
    servo_.Prepare(slewSpeed);         // period, neutral, faster slew than the legs
    servo_.Enable();
    servo_.Move(trimDeg_);             // start straight ahead
    setBeam(true);                     // always on while the program runs
}

Laser::~Laser() {
    try { stop(); } catch (...) {}     // never throw out of a destructor
}

float Laser::clamp(float deg) const {
    if (deg >  maxDeg_) return  maxDeg_;
    if (deg < -maxDeg_) return -maxDeg_;
    return deg;
}

void Laser::setBeam(bool on) {
    map_.Reg32_Write(LASER_PIO_BASE, 0, on ? 1u : 0u);   // bit 0 = laser on
    beamOn_ = on;
}

void Laser::aim(float deg)           { target_ = clamp(deg); }
void Laser::aimNormalized(float v)   { aim(v * maxDeg_); }
void Laser::center()                 { target_ = 0.0f; }

void Laser::update() {
    if (stopped_) return;
    smoothed_ += smoothing * (target_ - smoothed_);
    if (std::fabs(smoothed_ - current_) >= minStepDeg) {
        servo_.Move(smoothed_ + trimDeg_);   // just writes the new duty; doesn't wait
        current_ = smoothed_;
    }
}

void Laser::stop() {
    if (stopped_) return;
    stopped_ = true;
    setBeam(false);                    // beam off first, before anything else
    servo_.MoveNoCheck(trimDeg_);      // park straight ahead
    usleep(300000);                    // give it time to get there
    servo_.Disable();
}
