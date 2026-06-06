# Makefile for Processor Scheduling Simulation
CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
TARGET   = scheduler
SRCS     = main.cpp scheduler.cpp
OBJS     = $(SRCS:.cpp=.o)

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp scheduler.h
	$(CXX) $(CXXFLAGS) -c $<

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)

# Windows 兼容
ifeq ($(OS),Windows_NT)
	TARGET = scheduler.exe
	RM = del /Q
endif
