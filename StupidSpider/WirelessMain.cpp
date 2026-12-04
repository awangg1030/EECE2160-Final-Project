#include <iostream>
#include <cmath>
#include <csignal>
#include <string>
#include "Spider.cpp"
#include "RCReceiver.h"

using namespace std;

volatile sig_atomic_t stopRequested = 0;

const int FORWARD_CH = 0;
const int TURN_CH = 1;
const int ARM_CH = 3;

const float DEADZONE = 0.2;
const float FAILSAFE_US = 1150;

RCReceiver* activeReceiver = nullptr;

void HandleStop(int sig)
{
    stopRequested = sig;
}

bool RadioValid(RCReceiver& rc)
{
    return rc.valid(FORWARD_CH) &&
           rc.valid(TURN_CH) &&
           rc.valid(ARM_CH) &&
           rc.micros(FORWARD_CH) > FAILSAFE_US;
}

void CheckRadio()
{
    activeReceiver->update();

    if (!RadioValid(*activeReceiver))
        throw runtime_error("Receiver signal lost");

    if (activeReceiver->value(ARM_CH) < 0.5)
        throw runtime_error("Controller disarmed");
}

int main(int argc, char* argv[])
{
    signal(SIGINT, HandleStop);
    signal(SIGTERM, HandleStop);
    signal(SIGHUP, HandleStop);

    try
    {
        MMap map;

        if (!map.isMapped())
        {
            cout << "FPGA mapping failed" << endl;
            return 1;
        }

        RCReceiver rc(map);

        rc.setCalibration(FORWARD_CH,
            {50000, 75000, 100000, 500, false});

        rc.setCalibration(TURN_CH,
            {50000, 75000, 100000, 500, false});

        rc.setCalibration(ARM_CH,
            {50000, 75000, 100000, 500, false});

        // Default mode: test receiver without moving legs
        if (argc != 2 || string(argv[1]) != "--run")
        {
            cout << "Receiver test mode" << endl;

            while (true)
            {
                CheckStop();
                rc.update();

                cout << "CH3: "
                     << rc.micros(FORWARD_CH)
                     << " us | CH1: "
                     << rc.micros(TURN_CH)
                     << " us | CH5: "
                     << rc.micros(ARM_CH)
                     << " us | Valid: "
                     << RadioValid(rc)
                     << endl;

                Pause(200);
            }
        }

        cout << "Wireless Spider Control" << endl;
        cout << "Support the spider before arming."
             << endl;
        cout << "Switch CH5 OFF, center both sticks,"
             << " then switch CH5 ON." << endl;

        bool seenOff = false;

        while (true)
        {
            CheckStop();
            rc.update();

            if (!RadioValid(rc))
                seenOff = false;

            else
            {
                if (rc.value(ARM_CH) < -0.5)
                    seenOff = true;

                if (seenOff &&
                    rc.value(ARM_CH) > 0.5 &&
                    fabs(rc.value(FORWARD_CH)) < DEADZONE &&
                    fabs(rc.value(TURN_CH)) < DEADZONE)
                {
                    break;
                }
            }

            Pause(20);
        }

        activeReceiver = &rc;
        StopGuard() = CheckRadio;

        Spider spider;

        cout << "Resetting all servos..." << endl;
        spider.Init();

        cout << "Standing up..." << endl;
        spider.Standup();

        cout << "Controller ready!" << endl;

        int previousCommand = -1;

        while (true)
        {
            CheckStop();

            float forward = rc.value(FORWARD_CH);
            float turn = rc.value(TURN_CH);

            int command = 0;

            if (turn > DEADZONE)
                command = 4;

            else if (turn < -DEADZONE)
                command = 3;

            else if (forward > DEADZONE)
                command = 1;

            else if (forward < -DEADZONE)
                command = 2;

            if (command != previousCommand)
            {
                switch (command)
                {
                    case 1:
                        cout << "Forward" << endl;
                        break;

                    case 2:
                        cout << "Backward" << endl;
                        break;

                    case 3:
                        cout << "Left" << endl;
                        break;

                    case 4:
                        cout << "Right" << endl;
                        break;

                    default:
                        cout << "Idle" << endl;
                }

                previousCommand = command;
            }

            switch (command)
            {
                case 1:
                    spider.MoveForward();
                    break;

                case 2:
                    spider.MoveBackward();
                    break;

                case 3:
                    spider.LeftTurn();
                    break;

                case 4:
                    spider.RightTurn();
                    break;

                default:
                    Pause(20);
            }
        }
    }

    catch (const StopRequested&)
    {
        cout << "\nSpider stopped" << endl;
        return 0;
    }

    catch (const exception& e)
    {
        cerr << "\nStopped: " << e.what() << endl;
        return 1;
    }
}
