# Multi-Backend Pong Wars Makefile
# Supports: OpenACC (CUDA, CPU), and CPU fallback

# Compiler selection
# Use pgcc/nvc for NVIDIA HPC SDK (best OpenACC support)
# Use gcc for CPU-only builds
ACC_CC ?= nvc
ACC_CXX ?= nvc++
CPU_CC ?= gcc
CPU_CXX ?= g++

# Default to NVIDIA HPC compiler if available, otherwise GCC
CC := $(shell which $(ACC_CC) 2>/dev/null || which $(CPU_CC))
CXX := $(shell which $(ACC_CXX) 2>/dev/null || which $(CPU_CXX))

# Check if we have OpenACC support
HAS_OPENACC := $(shell $(CC) --version 2>/dev/null | grep -i "nvidia\|pgi" >/dev/null && echo 1 || echo 0)

# Base flags
CFLAGS = -std=c11 -O3 -Wall
CXXFLAGS = -std=c++11 -O3 -Wall

# OpenACC flags (if supported)
ifeq ($(HAS_OPENACC),1)
    ACCFLAGS = -acc -ta=tesla:cc60,cuda11.0 -Minfo=accel
    ACCFLAGS_MULTICORE = -acc -ta=multicore -Minfo=accel
    CFLAGS += -DHAS_OPENACC
    CXXFLAGS += -DHAS_OPENACC
else
    ACCFLAGS =
    ACCFLAGS_MULTICORE = -fopenmp
    CFLAGS += -fopenmp
    CXXFLAGS +=
endif

# Graphics libraries
LDFLAGS = -lglfw -lGLEW -lGL -lGLU -lm

# Targets
TARGET = pong_wars
TEST_TARGET = test_pong_wars

# Source files
SOURCES = main.cpp pong_wars.c backend_config.cpp
OBJECTS = main.o pong_wars.o backend_config.o
TEST_SOURCES = test_pong_wars.c pong_wars.c backend_config.cpp
TEST_OBJECTS = test_pong_wars.o pong_wars_test.o backend_config_test.o

# Default target
all: $(TARGET)

# Main executable
$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

# Test executable
$(TEST_TARGET): $(TEST_OBJECTS)
	$(CC) $(CFLAGS) $(ACCFLAGS) -o $@ $^ -lm

# Compile main.cpp
main.o: main.cpp pong_wars.h backend_config.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Compile pong_wars.c with OpenACC
pong_wars.o: pong_wars.c pong_wars.h backend_config.h
ifeq ($(HAS_OPENACC),1)
	$(CC) $(CFLAGS) $(ACCFLAGS) -c $< -o $@
else
	$(CPU_CC) $(CFLAGS) -fopenmp -c $< -o $@
endif

# Compile backend_config.cpp
backend_config.o: backend_config.cpp backend_config.h
ifeq ($(HAS_OPENACC),1)
	$(CXX) $(CXXFLAGS) $(ACCFLAGS) -c $< -o $@
else
	$(CPU_CXX) $(CXXFLAGS) -c $< -o $@
endif

# Test object files
test_pong_wars.o: test_pong_wars.c pong_wars.h backend_config.h
ifeq ($(HAS_OPENACC),1)
	$(CC) $(CFLAGS) $(ACCFLAGS) -c $< -o $@
else
	$(CPU_CC) $(CFLAGS) -fopenmp -c $< -o $@
endif

pong_wars_test.o: pong_wars.c pong_wars.h backend_config.h
ifeq ($(HAS_OPENACC),1)
	$(CC) $(CFLAGS) $(ACCFLAGS) -c $< -o $@
else
	$(CPU_CC) $(CFLAGS) -fopenmp -c $< -o $@
endif

backend_config_test.o: backend_config.cpp backend_config.h
ifeq ($(HAS_OPENACC),1)
	$(CXX) $(CXXFLAGS) $(ACCFLAGS) -c $< -o $@
else
	$(CPU_CXX) $(CXXFLAGS) -c $< -o $@
endif

# Build targets for specific backends
cuda: ACCFLAGS = -acc -ta=tesla:cc60 -Minfo=accel
cuda: clean all
	@echo "Built with CUDA backend support"

cpu: ACCFLAGS = -acc -ta=multicore -Minfo=accel
cpu: clean all
	@echo "Built with CPU multicore backend"

cpu-only: CC = $(CPU_CC)
cpu-only: CXX = $(CPU_CXX)
cpu-only: ACCFLAGS = -fopenmp
cpu-only: clean all
	@echo "Built with CPU-only (no OpenACC)"

# Test targets
test: $(TEST_TARGET)
	@echo "Running tests with default backend..."
	./$(TEST_TARGET)

test-cuda: $(TEST_TARGET)
	@echo "Running tests with CUDA backend..."
	PONG_BACKEND=cuda ./$(TEST_TARGET)

test-cpu: $(TEST_TARGET)
	@echo "Running tests with CPU backend..."
	PONG_BACKEND=cpu ./$(TEST_TARGET)

test-all: test-cpu test-cuda

# Run the simulation
run: $(TARGET)
	./$(TARGET)

run-cuda: $(TARGET)
	PONG_BACKEND=cuda ./$(TARGET)

run-cpu: $(TARGET)
	PONG_BACKEND=cpu ./$(TARGET)

# Clean build artifacts
clean:
	rm -f $(OBJECTS) $(TEST_OBJECTS) $(TARGET) $(TEST_TARGET)
	rm -f *.o

# Show build configuration
info:
	@echo "Build Configuration:"
	@echo "  CC: $(CC)"
	@echo "  CXX: $(CXX)"
	@echo "  Has OpenACC: $(HAS_OPENACC)"
	@echo "  CFLAGS: $(CFLAGS)"
	@echo "  ACCFLAGS: $(ACCFLAGS)"
	@echo "  LDFLAGS: $(LDFLAGS)"

# Help
help:
	@echo "Dynamic Pong Wars - Multi-Backend Build System"
	@echo ""
	@echo "Targets:"
	@echo "  all         - Build with auto-detected backend (default)"
	@echo "  cuda        - Build with CUDA backend (requires NVIDIA GPU)"
	@echo "  cpu         - Build with CPU multicore backend (OpenACC)"
	@echo "  cpu-only    - Build with CPU-only (no OpenACC, uses OpenMP)"
	@echo "  test        - Run tests with default backend"
	@echo "  test-cuda   - Run tests with CUDA backend"
	@echo "  test-cpu    - Run tests with CPU backend"
	@echo "  test-all    - Run tests on all available backends"
	@echo "  run         - Run simulation with auto-detected backend"
	@echo "  run-cuda    - Run simulation with CUDA backend"
	@echo "  run-cpu     - Run simulation with CPU backend"
	@echo "  clean       - Remove build artifacts"
	@echo "  info        - Show build configuration"
	@echo "  help        - Show this help message"
	@echo ""
	@echo "Environment Variables:"
	@echo "  PONG_BACKEND - Select backend (cuda, cpu, vulkan, metal)"
	@echo "  ACC_CC       - OpenACC C compiler (default: nvc)"
	@echo "  ACC_CXX      - OpenACC C++ compiler (default: nvc++)"
	@echo ""
	@echo "Examples:"
	@echo "  make cuda         # Build with CUDA support"
	@echo "  make test-all     # Test all backends"
	@echo "  PONG_BACKEND=cuda make run  # Run with CUDA"

.PHONY: all cuda cpu cpu-only test test-cuda test-cpu test-all run run-cuda run-cpu clean info help
