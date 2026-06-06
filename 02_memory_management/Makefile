# Makefile for Memory Management Simulation
CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
TARGET   = memory
SRCS     = main.cpp memory.cpp
OBJS     = $(SRCS:.cpp=.o)

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp memory.h
	$(CXX) $(CXXFLAGS) -c $<

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)

ifeq ($(OS),Windows_NT)
	TARGET = memory.exe
endif
