#include "SpiderLeg.cpp"
#include "WalkSpeed.h"
class Spider
{
    MMap map;
    SpiderLeg legs[6];
    int next = 0;
    int direction = 0;
    WalkSpeed walkingSpeed;
    uint32_t appliedSlew = ServoMotor::SLOW_SPEED;

    // Register 2 sets the PWM core adjustment speed. Change it only between
    // completed gait phases, never alter the period or joint angle limits.
    void SetLegSlew(uint32_t slew)
    {
        if (slew == appliedSlew) return;
        for (int i = 0; i < 18; i++)
        {
            CheckStop();
            if (!map.Motor_Reg32_Write(i, 2, slew))
                throw std::runtime_error("Leg speed register write failed");
        }
        appliedSlew = slew;
    }
    const int groups[2][3] = {{0,4,2},{3,1,5}};
    const float hip[6] = {-20,0,20,-20,0,20};
    const float down = 45, up = 60, ankle = 45;
    void WaitReady(int settleMs = 250)
    {
        auto start = std::chrono::steady_clock::now();
        Pause(40);
        while (true)
        {
            CheckStop();
            bool ready = true;
            for (int i = 0; i < 6; i++)
                if (!legs[i].Ready()) ready = false;
            if (ready) break;
            if (std::chrono::steady_clock::now() - start > std::chrono::seconds(15))
                throw std::runtime_error("Servo ready timeout");
            Pause(10);
        }
        Pause(settleMs);
    }
    void Knees(int group, float angle)
    {
        for (int i : groups[group]) legs[i].Move(SpiderLeg::Knee, angle);
    }
    void Hips(int group, float right, float left)
    {
        for (int i : groups[group])
            legs[i].Move(SpiderLeg::Hip, hip[i] + (i < 3 ? right : left));
    }
    void Step(int dir, float right, float left)
    {
        if (direction != 0 && direction != dir) Reset();
        const int settle = walkingSpeed.settleMs();
        SetLegSlew(walkingSpeed.slewRate(ServoMotor::SLOW_SPEED));
        Knees(next, up); WaitReady(settle);
        Hips(next, right, left);
        Hips(1-next, -right, -left); WaitReady(settle);
        Knees(next, down); WaitReady(settle);
        next = 1-next;
        direction = dir;
    }
public:
    Spider() : legs{SpiderLeg(map,0,true), SpiderLeg(map,3,true),
        SpiderLeg(map,6,true), SpiderLeg(map,9,false),
        SpiderLeg(map,12,false), SpiderLeg(map,15,false)}
    {
        if (!map.isMapped()) throw std::runtime_error("FPGA mapping failed");
        StopAll();
    }
    void StopAll() noexcept
    {
        for (int i = 0; i < 18; i++) map.Motor_Reg32_Write(i, 3, 1);
    }
    ~Spider() { StopAll(); }
    void Init()
    {
        StopAll();
        for (int i = 0; i < 6; i++) legs[i].Prepare();
        appliedSlew = ServoMotor::SLOW_SPEED;
        Pause(100);
        for (int i = 0; i < 6; i++) legs[i].Enable();
        WaitReady();
        next = direction = 0;
    }
    void Standup()
    {
        SetLegSlew(ServoMotor::SLOW_SPEED);
        for (int step = 1; step <= 9; step++)
        {
            for (int i = 0; i < 6; i++)
            {
                legs[i].Move(SpiderLeg::Hip, hip[i]*step/9.0);
                legs[i].Move(SpiderLeg::Knee, down*step/9.0);
                legs[i].Move(SpiderLeg::Ankle, ankle*step/9.0);
            }
            WaitReady();
        }
        for (int i = 0; i < 6; i++)
        {
            legs[i].Move(SpiderLeg::Knee, up); WaitReady();
            legs[i].Move(SpiderLeg::Knee, down); WaitReady();
        }
        next = direction = 0;
    }
    void Reset()
    {
        SetLegSlew(ServoMotor::SLOW_SPEED);
        for (int group = 0; group < 2; group++)
        {
            Knees(group, up); WaitReady();
            Hips(group, 0, 0); WaitReady();
            Knees(group, down); WaitReady();
        }
        next = direction = 0;
    }
    bool AdjustWalkingSpeed(int delta) { return walkingSpeed.adjust(delta); }
    int WalkingSpeedPercent() const { return walkingSpeed.percent(); }
    void MoveForward()  { Step(1, 12, 12); }
    void MoveBackward() { Step(2,-12,-12); }
    void LeftTurn()     { Step(3, 12,-12); }
    void RightTurn()    { Step(4,-12, 12); }
    void FollowPath()
    {
        for (int side = 0; side < 4; side++)
        {
            for (int i = 0; i < 4; i++) MoveForward();
            for (int i = 0; i < 6; i++) RightTurn();
        }
        Reset();
    }
};
