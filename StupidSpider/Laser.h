// Laser.h
// Aims the laser servo (motor id 18) and controls the beam through laser_pio.
// The beam turns on when the object is created and off in stop() / the destructor.
// aim() sets a target angle; update() moves toward it with smoothing and only
// writes to the servo when the angle has changed enough to matter.
#pragma once
#include <stdint.h>
#include "MMap.h"
#include "ServoMotor.h"

class Laser {
public:
    // slewSpeed goes into the PWM core's adjustment register (the legs use 1525)
    Laser(MMap &map, int motorId = 18, float maxDeg = 90.0f,
          float trimDeg = 0.0f, uint32_t slewSpeed = 6000);
    ~Laser();

    void  aim(float deg);              // target: -maxDeg (left) .. +maxDeg (right)
    void  aimNormalized(float v);      // target from -1..+1, e.g. RCReceiver::value()
    void  center();                    // target 0 = straight ahead
    void  update();                    // call once per loop
    void  stop();                      // beam off, park, stop the servo

    float angle() const { return current_; }   // last angle sent (without trim)
    bool  isOn()  const { return beamOn_; }

    // Tuning
    float smoothing  = 0.3f;           // 0..1; 1 = no smoothing
    float minStepDeg = 0.5f;           // skip writes smaller than this

private:
    MMap      &map_;
    ServoMotor servo_;
    float maxDeg_;
    float trimDeg_;
    float target_;
    float smoothed_;
    float current_;
    bool  stopped_;
    bool  beamOn_;

    float clamp(float deg) const;
    void  setBeam(bool on);
};
