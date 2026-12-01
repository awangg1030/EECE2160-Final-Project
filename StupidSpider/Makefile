.RECIPEPREFIX := >
CXX = g++
CXXFLAGS = -Wall -std=gnu++11 -D_FILE_OFFSET_BITS=64
.PHONY: all clean
all: spider
spider: Main.cpp Spider.cpp SpiderLeg.cpp ServoMotor.cpp Stop.h MMap.cpp MMap.h hps_0.h
>$(CXX) $(CXXFLAGS) Main.cpp MMap.cpp -o spider -lrt
clean:
>rm -f spider *.o
