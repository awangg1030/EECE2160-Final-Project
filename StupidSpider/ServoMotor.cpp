#include "MMap.h"
#include "Stop.h"
#include <chrono>

class ServoMotor
{
    MMap& map;
    int id;
public:
    ServoMotor(MMap& m, int n) : map(m), id(n) {}
    void Prepare()
    {
        CheckStop();
        map.Motor_Reg32_Write(id, 0, 1000000); // 20 ms
        map.Motor_Reg32_Write(id, 1, 75000);   // 1.5 ms neutral
        map.Motor_Reg32_Write(id, 2, 1525);    // slow adjustment
    }
    void Enable()
    {
        CheckStop();
        map.Motor_Reg32_Write(id, 3, 0);
    }
    void Move(float angle)
    {
        CheckStop();
        if (angle > 60) angle = 60;
        if (angle < -60) angle = -60;
        uint32_t dc = 75000 + angle * (50000.0 / 90.0);
        map.Motor_Reg32_Write(id, 1, dc);
    }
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
