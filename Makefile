NVCC = nvcc
CXX = g++
CXXFLAGS = -std=c++11 -O3
NVCCFLAGS = -std=c++11 -O3 -arch=sm_60
LDFLAGS = -lglfw -lGLEW -lGL -lGLU

TARGET = pong_wars
SOURCES = main.cpp pong_wars.cu
OBJECTS = main.o pong_wars.o

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(NVCC) $(NVCCFLAGS) -o $@ $^ $(LDFLAGS)

main.o: main.cpp pong_wars.cuh
	$(CXX) $(CXXFLAGS) -c $< -o $@

pong_wars.o: pong_wars.cu pong_wars.cuh
	$(NVCC) $(NVCCFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
