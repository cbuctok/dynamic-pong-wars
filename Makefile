NVCC = nvcc
CXX = g++
CXXFLAGS = -std=c++11 -O3
NVCCFLAGS = -std=c++11 -O3 -arch=sm_60
LDFLAGS = -lglfw -lGLEW -lGL -lGLU

TARGET = pong_wars
TEST_TARGET = test_pong_wars
SOURCES = main.cpp pong_wars.cu
OBJECTS = main.o pong_wars.o
TEST_OBJECTS = test_pong_wars.o pong_wars.o

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(NVCC) $(NVCCFLAGS) -o $@ $^ $(LDFLAGS)

$(TEST_TARGET): $(TEST_OBJECTS)
	$(NVCC) $(NVCCFLAGS) -o $@ $^

main.o: main.cpp pong_wars.cuh
	$(CXX) $(CXXFLAGS) -c $< -o $@

pong_wars.o: pong_wars.cu pong_wars.cuh
	$(NVCC) $(NVCCFLAGS) -c $< -o $@

test_pong_wars.o: test_pong_wars.cu pong_wars.cuh
	$(NVCC) $(NVCCFLAGS) -c $< -o $@

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -f $(OBJECTS) $(TEST_OBJECTS) $(TARGET) $(TEST_TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all test clean run
