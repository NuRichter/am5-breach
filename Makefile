CXX      := g++
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra -Wpedantic \
            -Iinclude -march=znver5
LDFLAGS  :=

SRC := src/main.cpp \
       src/binary_stack.cpp \
       src/cpuid_deep.cpp \
       src/msr_probe.cpp \
       src/pci_scan.cpp

OBJ := $(SRC:src/%.cpp=build/%.o)
BIN := am5-breach

.PHONY: all clean run setup

all: $(BIN)

$(BIN): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build:
	mkdir -p build

run: all
	@echo "[!] needs root + msr module"
	sudo modprobe msr
	sudo ./$(BIN)

setup:
	bash shell/setup.sh

clean:
	rm -rf build $(BIN) data/*.bin
