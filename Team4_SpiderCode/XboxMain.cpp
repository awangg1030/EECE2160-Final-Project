#include <iostream>
#include <string>
#include <memory>
#include <cmath>
#include <csignal>
#include "Spider.cpp"
#include "XboxInput.h"
#include "AuxServo.h"

volatile sig_atomic_t stopRequested = 0;
Pad* activePad = nullptr;
AuxServo* activeServo = nullptr;
Spider* activeSpider = nullptr;
PadState state;
const float DEADZONE = 0.25f;

void HandleStop(int sig) { stopRequested = sig; }

void CheckController()
{
    if (!activePad->update(state))
        throw std::runtime_error("Controller input lost");
    if (state.stop)
        throw std::runtime_error("Emergency stop pressed");
    if (activeServo) activeServo->update(state.lt, state.rt);
    if (activeSpider && state.speedDelta && activeSpider->AdjustWalkingSpeed(state.speedDelta))
        std::cout << "Walking speed setting: " << activeSpider->WalkingSpeedPercent() << "%" << std::endl;
}

int main(int argc, char* argv[])
{
    signal(SIGINT, HandleStop);
    signal(SIGTERM, HandleStop);
    signal(SIGHUP, HandleStop);
    bool run = false, relay = false;
    std::string device, peer;
    try
    {
        for (int i = 1; i < argc; ++i)
        {
            std::string arg = argv[i];
            if (arg == "--run") run = true;
            else if (arg == "--device" && i + 1 < argc) device = argv[++i];
            else if (arg == "--relay" && i + 1 < argc) { relay = true; peer = argv[++i]; }
            else throw std::runtime_error("Usage: spider_xbox [--run] [--device /dev/input/eventN | --relay LAPTOP_IP]");
        }
        if (relay && !device.empty())
            throw std::runtime_error("Select USB or relay, not both");
        std::unique_ptr<Pad> pad;
        if (relay) pad.reset(new RelayPad(peer));
        else pad.reset(new USBPad(device));

        if (!run)
        {
            WalkSpeed testSpeed;
            std::cout << "Test mode: no FPGA access or servo movement.\n";
            while (true)
            {
                CheckStop();
                if (pad->update(state)) {
                    testSpeed.adjust(state.speedDelta);
                    std::cout << "Forward: " << state.forward << " | Turn: " << state.turn
                              << " | LT: " << state.lt << " | RT: " << state.rt
                              << " | A: " << state.arm << " | Stop: " << state.stop
                              << " | X: " << state.reset << " | Speed: " << testSpeed.percent() << "%" << std::endl;
                }
                Pause(100);
            }
        }

        std::cout << "Support the spider. Release A, then press A to stand up.\n"
                  << "B / Menu / Ctrl+C: stop and disable motors.\n"
                  << "Left stick Y: forward/back; right stick X: turn; X: reset.\n"
                  << "LT/RT: auxiliary servo left/right (if configured).\n"
                  << "D-pad up/down: leg motion speed +/-5 percentage points (50-200%).\n";
        bool released = false;
        while (true)
        {
            CheckStop();
            if (pad->update(state))
            {
                if (state.stop) throw std::runtime_error("Emergency stop pressed");
                if (!state.arm) released = true;
                if (released && state.arm &&
                    std::fabs(state.forward) < DEADZONE &&
                    std::fabs(state.turn) < DEADZONE && state.lt < 0.10f && state.rt < 0.10f) break;
            }
            Pause(20);
        }

        activePad = pad.get();
        StopGuard() = CheckController;
        Spider spider;
        spider.Init();
        spider.Standup();
        AuxServo aux;
        if (aux.available()) {
            activeServo = &aux;
            std::cout << "GPIO_0[0] auxiliary servo enabled. LT/RT to move.\n";
        }
        else std::cout << "Auxiliary servo unavailable: program the new GPIO_0 FPGA image. Walking remains enabled.\n";
        activeSpider = &spider;
        std::cout << "Walking speed setting: 100%" << std::endl;
        std::cout << "Ready. Release sticks to finish the current step and idle.\n";

        int previous = -1;
        bool resetHeld = false;
        while (true)
        {
            CheckStop();
            if (state.reset && !resetHeld)
            {
                resetHeld = true;
                spider.Reset();
                continue;
            }
            if (!state.reset) resetHeld = false;
            int command = 0;
            if (state.turn > DEADZONE) command = 4;
            else if (state.turn < -DEADZONE) command = 3;
            else if (state.forward > DEADZONE) command = 1;
            else if (state.forward < -DEADZONE) command = 2;
            if (command != previous)
            {
                const char* names[] = {"Idle", "Forward", "Backward", "Left", "Right"};
                std::cout << names[command] << std::endl;
                previous = command;
            }
            switch (command)
            {
                case 1: spider.MoveForward(); break;
                case 2: spider.MoveBackward(); break;
                case 3: spider.LeftTurn(); break;
                case 4: spider.RightTurn(); break;
                default: Pause(20); break;
            }
        }
    }
    catch (const StopRequested&)
    {
        StopGuard() = nullptr;
        activeSpider = nullptr;
        activeServo = nullptr;
        std::cout << "\nSpider stopped.\n";
        return 0;
    }
    catch (const std::exception& e)
    {
        StopGuard() = nullptr;
        activeSpider = nullptr;
        activeServo = nullptr;
        std::cerr << "\nStopped: " << e.what() << std::endl;
        return 1;
    }
}
