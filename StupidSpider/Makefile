.RECIPEPREFIX := >

CXX = g++
CXXFLAGS = -Wall -std=gnu++11 -D_FILE_OFFSET_BITS=64

.PHONY: all wireless clean

all: spider

spider: Main.cpp Spider.cpp SpiderLeg.cpp ServoMotor.cpp Stop.h MMap.cpp MMap.h hps_0.h
>$(CXX) $(CXXFLAGS) Main.cpp MMap.cpp -o spider -lrt

wireless: spider_wireless

spider_wireless: WirelessMain.cpp RCReceiver.cpp RCReceiver.h Spider.cpp SpiderLeg.cpp ServoMotor.cpp Stop.h MMap.cpp MMap.h hps_0.h
>$(CXX) $(CXXFLAGS) WirelessMain.cpp RCReceiver.cpp MMap.cpp -o spider_wireless -lrt

dial_servo: dial_servo.cpp RCReceiver.cpp Laser.cpp MMap.cpp
>$(CXX) $(CXXFLAGS) -O2 -o $@ $^

clean:
>rm -f spider spider_wireless dial_servo *.o
