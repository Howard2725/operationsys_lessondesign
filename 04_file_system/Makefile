# Makefile for File System Simulation
CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
TARGET   = filesystem
SRCS     = main.cpp filesystem.cpp
OBJS     = $(SRCS:.cpp=.o)

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp filesystem.h
	$(CXX) $(CXXFLAGS) -c $<

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)

ifeq ($(OS),Windows_NT)
	TARGET = filesystem.exe
endif
