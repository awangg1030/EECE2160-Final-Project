#include "WalkSpeed.h"
#include <cassert>
#include <iostream>
int main() {
    WalkSpeed speed;
    SpeedButtons buttons;
    assert(speed.percent() == 100 && speed.settleMs() == 250);
    assert(speed.adjust(buttons.update(true,false)));
    assert(speed.percent() == 105 && speed.settleMs() == 238);
    assert(!speed.adjust(buttons.update(true,false)));
    assert(buttons.update(false,false) == 0);
    assert(speed.adjust(buttons.update(false,true)));
    assert(speed.percent() == 100);
    assert(!speed.adjust(buttons.update(false,true)));
    assert(buttons.update(false,false) == 0);
    assert(buttons.update(true,true) == 0);
    assert(buttons.update(false,false) == 0);
    assert(speed.adjust(100));
    assert(speed.percent() == 150 && speed.settleMs() == 167);
    assert(!speed.adjust(1));
    assert(speed.adjust(-100));
    assert(speed.percent() == 50 && speed.settleMs() == 500);
    assert(!speed.adjust(-1));
    std::cout << "Walking speed checks passed\n";
}
