.RECIPEPREFIX := >
CXX = g++
CXXFLAGS = -Wall -std=gnu++11 -D_FILE_OFFSET_BITS=64
.PHONY: all clean
all: spider
spider: Main.cpp Spider.cpp SpiderLeg.cpp ServoMotor.cpp Stop.h MMap.cpp MMap.h hps_0.h RCReceiver.cpp Laser.cpp
>$(CXX) $(CXXFLAGS) Main.cpp MMap.cpp -o spider -lrt
dial_servo: dial_servo.cpp RCReceiver.cpp Laser.cpp MMap.cpp
>$(CXX) -std=gnu++11 -O2 -o $@ $^
clean:
>rm -f spider *.o
