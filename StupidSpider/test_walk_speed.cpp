#include "WalkSpeed.h"
#include <cassert>
#include <iostream>
int main() {
    WalkSpeed speed;
    SpeedButtons buttons;
    assert(speed.percent() == 100 && speed.settleMs() == 250);
    assert(speed.slewRate(1525) == 1525);
    assert(speed.adjust(buttons.update(true,false)));
    assert(speed.percent() == 105 && speed.settleMs() == 238);
    assert(speed.slewRate(1525) == 1601);
    assert(!speed.adjust(buttons.update(true,false)));
    assert(buttons.update(false,false) == 0);
    assert(speed.adjust(buttons.update(false,true)));
    assert(speed.percent() == 100);
    assert(!speed.adjust(buttons.update(false,true)));
    assert(buttons.update(false,false) == 0);
    assert(buttons.update(true,true) == 0);
    assert(buttons.update(false,false) == 0);
    assert(speed.adjust(100));
    assert(speed.percent() == 200 && speed.settleMs() == 125);
    assert(speed.slewRate(1525) == 3050);
    assert(!speed.adjust(1));
    assert(speed.adjust(-100));
    assert(speed.percent() == 50 && speed.settleMs() == 500);
    assert(speed.slewRate(1525) == 763);
    assert(!speed.adjust(-1));
    std::cout << "Walking speed checks passed\n";
}
