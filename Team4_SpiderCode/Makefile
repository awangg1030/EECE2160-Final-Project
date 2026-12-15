.RECIPEPREFIX := >

CXX = g++
CXXFLAGS = -Wall -std=gnu++11 -D_FILE_OFFSET_BITS=64

.PHONY: all wireless xbox test-xbox clean

all: spider

spider: Main.cpp WalkSpeed.h Spider.cpp SpiderLeg.cpp ServoMotor.cpp Stop.h MMap.cpp MMap.h hps_0.h
>$(CXX) $(CXXFLAGS) Main.cpp MMap.cpp -o spider -lrt

wireless: spider_wireless

spider_wireless: WalkSpeed.h WirelessMain.cpp RCReceiver.cpp RCReceiver.h Spider.cpp SpiderLeg.cpp ServoMotor.cpp Stop.h MMap.cpp MMap.h hps_0.h
>$(CXX) $(CXXFLAGS) WirelessMain.cpp RCReceiver.cpp MMap.cpp -o spider_wireless -lrt

dial_servo: dial_servo.cpp RCReceiver.cpp Laser.cpp MMap.cpp
>$(CXX) $(CXXFLAGS) -O2 -o $@ $^

xbox: spider_xbox

spider_xbox: XboxMain.cpp XboxInput.h AuxServo.h WalkSpeed.h Spider.cpp SpiderLeg.cpp ServoMotor.cpp ServoMotor.h Stop.h MMap.cpp MMap.h hps_0.h
>$(CXX) $(CXXFLAGS) XboxMain.cpp MMap.cpp -o spider_xbox -lrt

test-xbox:
>$(CXX) $(CXXFLAGS) test_aux_servo.cpp -o /tmp/spider_aux_test
>/tmp/spider_aux_test
>$(CXX) $(CXXFLAGS) test_walk_speed.cpp -o /tmp/spider_speed_test
>/tmp/spider_speed_test

clean:
>rm -f spider spider_wireless spider_xbox dial_servo *.o
