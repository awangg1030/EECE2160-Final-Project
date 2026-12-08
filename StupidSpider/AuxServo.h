#pragma once
#include <chrono>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include "MMap.h"
#include "Stop.h"

// Auxiliary three-wire PWM servo. The Qsys design assigns PWM18 at 0x220
// and sysid 216018 at 0x158. The old generated header may be used for the
// unchanged leg registers. Never access PWM18 unless the loaded image ID
// matches this design; the old RC image has ID 0.
class AuxServo {
    using Clock = std::chrono::steady_clock;
    static constexpr uint32_t BASE = 0x220u;
    static constexpr uint32_t SYSTEM_ID_BASE = 0x158u;
    static constexpr uint32_t SYSTEM_ID = 216018u;
    static constexpr uint32_t PERIOD = 1000000u;
    float angle = 0, sent = 0;
    Clock::time_point previous = Clock::now();
    MMap map;
    bool enabled = false;

    void write(uint32_t reg, uint32_t value) {
        if (!map.Reg32_Write(BASE, reg, value))
            throw std::runtime_error("Auxiliary servo register write failed");
    }

public:
    AuxServo() {
        if (!map.isMapped()) throw std::runtime_error("Auxiliary servo mapping failed");
        if (map.Reg32_Read(SYSTEM_ID_BASE, 0) != SYSTEM_ID) {
            std::cerr << "Auxiliary servo disabled: FPGA system ID mismatch. Program the new SOF.\n";
            return;
        }
        CheckStop();
        write(3, 1); // disable output before setting up PWM
        try {
            write(0, PERIOD); // 50 Hz at 50 MHz
            write(1, 75000u); // neutral 1.5 ms
            write(2, 1525u); // same adjustment speed as leg servos
            CheckStop();
            write(3, 0);
            enabled = true;
        } catch (...) {
            map.Reg32_Write(BASE, 3, 1);
            throw;
        }
        previous = Clock::now();
    }
    ~AuxServo() {
        if (enabled) map.Reg32_Write(BASE, 3, 1);
    }
    AuxServo(const AuxServo&) = delete;
    AuxServo& operator=(const AuxServo&) = delete;
    bool available() const { return enabled; }

    static float nextAngle(float current, float lt, float rt, float dt) {
        const float deadzone = 0.10f;
        lt = lt < deadzone ? 0 : (lt > 1 ? 1 : lt);
        rt = rt < deadzone ? 0 : (rt > 1 ? 1 : rt);
        dt = dt < 0 ? 0 : (dt > 0.05f ? 0.05f : dt);
        float next = current + (rt - lt) * 30.0f * dt;
        return next < -60 ? -60 : next > 60 ? 60 : next;
    }

    static uint32_t pulseTicks(float degrees) {
        if (degrees < -60.0f) degrees = -60.0f;
        if (degrees > 60.0f) degrees = 60.0f;
        return static_cast<uint32_t>(75000.0 + degrees * (50000.0 / 90.0) + 0.5);
    }

    // The caller checks controller/stop state; do not recurse into StopGuard.
    void update(float lt, float rt) {
        if (!enabled) return;
        auto now = Clock::now();
        float dt = std::chrono::duration<float>(now - previous).count();
        previous = now;
        angle = nextAngle(angle, lt, rt, dt);
        if (std::fabs(angle - sent) >= 0.25f) {
            write(1, pulseTicks(angle));
            sent = angle;
        }
    }
};

#ifdef PWM18_BASE
static_assert(PWM18_BASE == 0x220u, "Unexpected PWM18 address; use matching Qsys design");
#endif
#ifdef SYSID_QSYS_BASE
static_assert(SYSID_QSYS_BASE == 0x158u, "Unexpected system ID address");
#endif
