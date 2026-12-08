#pragma once
#include <chrono>
#include <cmath>
#include <iostream>
#include "ServoMotor.h"

// Optional, generic auxiliary servo only. No beam or other output is enabled.
// Only use the generated address map from the actual programmed FPGA image.
class AuxServo {
    using Clock = std::chrono::steady_clock;
    float angle = 0, sent = 0;
    Clock::time_point previous = Clock::now();
#ifdef PWM18_BASE
    MMap map;
    ServoMotor motor;
    bool enabled = false;
#endif
public:
#ifdef PWM18_BASE
    AuxServo() : motor(map, 18, 60.0f) {
        if (!map.isMapped()) throw std::runtime_error("Auxiliary servo mapping failed");
#if defined(SYSID_QSYS_BASE)
        // Never write a PWM18 address on the old RC image.
        if (map.Reg32_Read(SYSID_QSYS_BASE, 0) != 216018u) {
            std::cerr << "Auxiliary servo disabled: FPGA system ID mismatch.\n";
            return;
        }
#else
        return; // no way to verify the loaded FPGA design
#endif
        motor.Disable();
        try {
            motor.Prepare(1525);
            motor.Enable();
            enabled = true;
        } catch (...) {
            motor.Disable();
            throw;
        }
        previous = Clock::now();
    }
    ~AuxServo() { if (enabled) motor.Disable(); }
    bool available() const { return enabled; }
#else
    AuxServo() = default;
    bool available() const { return false; }
#endif

    // Pure math, also testable without any FPGA or servo.
    static float nextAngle(float current, float lt, float rt, float dt) {
        const float deadzone = 0.10f;
        lt = lt < deadzone ? 0 : (lt > 1 ? 1 : lt);
        rt = rt < deadzone ? 0 : (rt > 1 ? 1 : rt);
        dt = dt < 0 ? 0 : (dt > 0.05f ? 0.05f : dt);
        float next = current + (rt - lt) * 30.0f * dt;
        return next < -60 ? -60 : next > 60 ? 60 : next;
    }

    // Called by CheckController, including during blocking leg movements.
    // MoveNoCheck avoids recursive calls into the stop guard; the caller checks
    // input and emergency-stop state before entering this method.
    void update(float lt, float rt) {
#ifdef PWM18_BASE
        if (!enabled) return;
        auto now = Clock::now();
        float dt = std::chrono::duration<float>(now - previous).count();
        previous = now;
        angle = nextAngle(angle, lt, rt, dt);
        if (std::fabs(angle - sent) >= 0.25f) {
            motor.MoveNoCheck(angle);
            sent = angle;
        }
#else
        (void)lt;
        (void)rt;
#endif
    }
};
