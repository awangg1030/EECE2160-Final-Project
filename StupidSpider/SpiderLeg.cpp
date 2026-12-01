#include "ServoMotor.cpp"
class SpiderLeg
{
    ServoMotor motors[3];
    bool reverse;
public:
    enum Joint { Hip, Knee, Ankle };
    SpiderLeg(MMap& map, int id, bool rev) :
        motors{ServoMotor(map,id), ServoMotor(map,id+1), ServoMotor(map,id+2)},
        reverse(rev) {}
    void Prepare()
    {
        for (int j = 0; j < 3; j++) motors[j].Prepare();
    }
    void Enable()
    {
        for (int j = 0; j < 3; j++)
        {
            motors[j].Enable();
            motors[j].Wait();
        }
    }
    void Move(Joint j, float angle)
    {
        motors[j].Move(reverse ? -angle : angle);
    }
    bool Ready()
    {
        return motors[0].Ready() && motors[1].Ready() && motors[2].Ready();
    }
};
