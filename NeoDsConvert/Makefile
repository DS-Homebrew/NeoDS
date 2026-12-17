CXX ?= g++
CC  ?= gcc

BIN_DIR := bin
TARGET  := $(BIN_DIR)/NeoDsConvert
ifeq ($(OS),Windows_NT)
	TARGET := $(BIN_DIR)/NeoDsConvert.exe
endif

CFLAGS   := -O2 -std=gnu89 -IMinizip -INeoDsConvert
CXXFLAGS := -O2 -Wno-write-strings -Wno-c++11-narrowing -IMinizip -INeoDsConvert
LDFLAGS  := -lz

CPP_SRCS := $(wildcard NeoDsConvert/*.cpp)
C_SRCS   := Minizip/unzip.c Minizip/ioapi.c

CPP_OBJS := $(CPP_SRCS:.cpp=.o)
C_OBJS   := $(C_SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(CPP_OBJS) $(C_OBJS)
	@mkdir -p $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

NeoDsConvert/%.o: NeoDsConvert/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

Minizip/%.o: Minizip/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(CPP_OBJS) $(C_OBJS)
	rm -rf $(BIN_DIR)

.PHONY: all clean
