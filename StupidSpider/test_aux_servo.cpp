#include <cassert>
#include <cmath>
#include <iostream>
#include "AuxServo.h"

int main() {
    assert(AuxServo::nextAngle(0, 0, 0, .05f) == 0);
    assert(AuxServo::nextAngle(0, .05f, .05f, .05f) == 0);
    assert(AuxServo::nextAngle(0, 1, 1, .05f) == 0);
    assert(std::fabs(AuxServo::nextAngle(0, 1, 0, .05f) + 1.5f) < .001f);
    assert(std::fabs(AuxServo::nextAngle(0, 0, 1, .05f) - 1.5f) < .001f);
    assert(AuxServo::nextAngle(59.9f, 0, 1, .05f) == 60);
    assert(AuxServo::nextAngle(-59.9f, 1, 0, .05f) == -60);
    assert(AuxServo::nextAngle(10, 0, 0, .05f) == 10);
    assert(AuxServo::nextAngle(0, 0, 1, 10) == 1.5f);
    std::cout << "Auxiliary servo math checks passed\n";
}
