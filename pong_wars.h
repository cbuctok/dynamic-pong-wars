#ifndef PONG_WARS_H
#define PONG_WARS_H

#include "backend_config.h"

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
typedef struct {
    float x, y;
    float vx, vy;
    int team; // 0 for day, 1 for night
} Ball;

// Structure for color (RGB)
typedef struct {
    float r, g, b;
} Color;

// Host functions
void initializePongWars(AcceleratorBackend backend);
void cleanupPongWars();
void updateSimulation();
void resetSimulation();
void getGridData(int* gridData);
void getBallData(Ball* ballData);
void getScores(int* dayScore, int* nightScore);
void setColors(Color dayColor, Color nightColor);

#endif // PONG_WARS_H
