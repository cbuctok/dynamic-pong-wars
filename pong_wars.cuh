#ifndef PONG_WARS_CUH
#define PONG_WARS_CUH

#include <cuda_runtime.h>

// Constants
#define TILE_SIZE 25
#define CANVAS_WIDTH 600
#define CANVAS_HEIGHT 600
#define GRID_WIDTH (CANVAS_WIDTH / TILE_SIZE)
#define GRID_HEIGHT (CANVAS_HEIGHT / TILE_SIZE)
#define GRID_SIZE (GRID_WIDTH * GRID_HEIGHT)
#define NUM_BALLS 2
#define MAX_SPEED 10.0f
#define MIN_SPEED 5.0f
#define ACCELERATION 0.1f

// Structure for ball data
struct Ball {
    float x, y;
    float vx, vy;
    int team; // 0 for day, 1 for night
};

// Structure for color (RGB)
struct Color {
    float r, g, b;
};

// Host functions
void initializePongWars();
void cleanupPongWars();
void updateSimulation();
void resetSimulation();
void getGridData(int* gridData);
void getBallData(Ball* ballData);
void getScores(int* dayScore, int* nightScore);
void setColors(Color dayColor, Color nightColor);

// CUDA kernels
__global__ void updateBallsKernel(Ball* balls, int* ownership, int numBalls);
__global__ void detectCollisionsKernel(Ball* balls, int* ownership, int numBalls);
__global__ void computeScoresKernel(int* ownership, int* dayScore, int* nightScore);

#endif // PONG_WARS_CUH
