#ifndef STOP_H
#define STOP_H

#include <csignal>
#include <unistd.h>
#include <stdexcept>

extern volatile sig_atomic_t stopRequested;

struct StopRequested {};

typedef void (*StopGuardFunction)();

inline StopGuardFunction& StopGuard()
{
    static StopGuardFunction guard = nullptr;
    return guard;
}

inline void CheckStop()
{
    if (stopRequested)
        throw StopRequested();

    if (StopGuard() != nullptr)
        StopGuard()();
}

inline void Pause(int ms)
{
    for (int i = 0; i < ms; i += 10)
    {
        CheckStop();
        usleep(10000);
    }

    CheckStop();
}

#endif
