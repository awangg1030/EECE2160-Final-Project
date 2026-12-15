// dial_servo.cpp
// Turn the RC dial to aim the laser: -90 = left, 0 = straight ahead, +90 = right.
// The laser beam is on while this runs. Run with sudo (it needs /dev/mem).
#include <csignal>
#include <cstdio>
#include <unistd.h>
#include "MMap.h"
#include "Stop.h"
#include "RCReceiver.h"
#include "Laser.h"

// Stop.h declares this as extern; every program must define it exactly once.
// Ctrl+C sets it, and CheckStop() / Pause() then throw StopRequested.
volatile sig_atomic_t stopRequested = 0;
static void onSigint(int) { stopRequested = 1; }

const int DIAL_CH = 2;                 // FPGA capture input that receiver CH6 is wired to

int main() {
    std::signal(SIGINT, onSigint);

    MMap map;
    if (!map.isMapped()) {
        std::fprintf(stderr, "Could not map /dev/mem. Run with sudo.\n");
        return 1;
    }

    RCReceiver rc(map);
    // From your A3 measurements: min, center, max, deadband (ticks), reverse
    rc.setCalibration(DIAL_CH, {55000, 75000, 95000, 500, false});

    try {
        Laser laser(map, 18, 90.0f);

        int printDiv = 0;
        while (!stopRequested) {
            rc.update();

            if (rc.valid(DIAL_CH)) laser.aimNormalized(rc.value(DIAL_CH));
            else                   laser.center();      // failsafe: no signal

            laser.update();                             // throws StopRequested after Ctrl+C

            if (++printDiv >= 10) {
                printDiv = 0;
                std::printf("dial=%7.1f us  valid=%d  angle=%6.1f\n",
                            rc.micros(DIAL_CH), rc.valid(DIAL_CH), laser.angle());
                std::fflush(stdout);
            }
            usleep(20000);                              // one RC frame
        }
        laser.stop();
    } catch (const StopRequested&) {
        // Ctrl+C: the Laser destructor has already turned the beam off and parked the servo
    }

    std::printf("\nStopped.\n");
    return 0;
}