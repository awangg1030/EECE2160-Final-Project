#ifndef SERVOMOTOR_H_
#define SERVOMOTOR_H_
#include "MMap.h"
#include "Stop.h"
#include <chrono>
#include <stdexcept>
#include <stdint.h>

class ServoMotor
{
    MMap& map;
    int id;
    float maxAngle;

    // Converts an angle to a duty value (75,000 = 1.5 ms = 0 degrees) and writes it.
    void writeAngle(float angle)
    {
        if (angle > maxAngle) angle = maxAngle;
        if (angle < -maxAngle) angle = -maxAngle;
        uint32_t dc = (uint32_t)(75000 + angle * (50000.0 / 90.0) + 0.5);   // round, don't truncate
        map.Motor_Reg32_Write(id, 1, dc);
    }

public:
    static constexpr uint32_t SLOW_SPEED = 1525;   // the legs' slow adjustment
    static constexpr float    HARD_LIMIT = 90.0f;  // 0.5 to 2.5 ms; never go past this

    // maxAngleDeg defaults to the original +/-60, so the legs behave exactly as before.
    // It is capped at +/-90 so a typo can't drive a servo past its range.
    ServoMotor(MMap& m, int n, float maxAngleDeg = 60.0f) : map(m), id(n), maxAngle(maxAngleDeg)
    {
        if (maxAngle < 0.0f) maxAngle = -maxAngle;
        if (maxAngle > HARD_LIMIT) maxAngle = HARD_LIMIT;
    }

    void Prepare(uint32_t speed = SLOW_SPEED)
    {
        CheckStop();
        map.Motor_Reg32_Write(id, 0, 1000000); // 20 ms
        map.Motor_Reg32_Write(id, 1, 75000);   // 1.5 ms neutral
        map.Motor_Reg32_Write(id, 2, speed);   // adjustment speed
    }
    void Enable()
    {
        CheckStop();
        map.Motor_Reg32_Write(id, 3, 0);
    }
    void Move(float angle)
    {
        CheckStop();
        writeAngle(angle);
    }

    // Shutdown versions: no CheckStop(), so they still work after Ctrl+C
    // and can be called from destructors.
    void MoveNoCheck(float angle) { writeAngle(angle); }
    void Disable() { map.Motor_Reg32_Write(id, 3, 1); }   // stop bit: same register Enable() clears

    bool Ready()
    {
        return (map.Motor_Reg32_Read(id, 2) & 1u) != 0;
    }
    void Wait()
    {
        auto start = std::chrono::steady_clock::now();
        Pause(40);
        while (!Ready())
        {
            if (std::chrono::steady_clock::now() - start > std::chrono::seconds(15))
                throw std::runtime_error("Servo ready timeout");
            Pause(10);
        }
        Pause(150);
    }
};

#endif /* SERVOMOTOR_H_ */