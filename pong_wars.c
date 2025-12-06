#include "pong_wars.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <string.h>

#ifdef _OPENACC
#include <openacc.h>
#endif

#ifdef _OPENMP
#include <omp.h>
#endif

// Device/Host memory
static Ball* balls = NULL;
static int* ownership = NULL;
static int* dayScore = NULL;
static int* nightScore = NULL;

// Host-only memory
static Color dayColor = {1.0f, 1.0f, 1.0f};
static Color nightColor = {0.0f, 0.0f, 0.0f};
static unsigned int* randSeeds = NULL;

// Simple random number generator (thread-safe, device-compatible)
static inline float randomFloat(unsigned int* seed) {
    *seed = (*seed * 1103515245 + 12345) & 0x7fffffff;
    return (float)(*seed) / (float)0x7fffffff;
}

// Check boundaries and bounce balls
static inline void checkBoundaries(Ball* ball) {
    const float halfTile = TILE_SIZE / 2.0f;

    if (ball->x < halfTile || ball->x > CANVAS_WIDTH - halfTile) {
        ball->vx = -ball->vx;
        ball->x = fmaxf(halfTile, fminf(CANVAS_WIDTH - halfTile, ball->x));
    }
    if (ball->y < halfTile || ball->y > CANVAS_HEIGHT - halfTile) {
        ball->vy = -ball->vy;
        ball->y = fmaxf(halfTile, fminf(CANVAS_HEIGHT - halfTile, ball->y));
    }
}

// Update ball physics with random acceleration
static void updateBalls() {
    #pragma acc parallel loop present(balls[0:NUM_BALLS], randSeeds[0:NUM_BALLS])
    for (int i = 0; i < NUM_BALLS; i++) {
        Ball* ball = &balls[i];
        unsigned int* seed = &randSeeds[i];

        // Add random acceleration
        ball->vx += (randomFloat(seed) - 0.5f) * ACCELERATION;
        ball->vy += (randomFloat(seed) - 0.5f) * ACCELERATION;

        // Clamp speed
        float speed = sqrtf(ball->vx * ball->vx + ball->vy * ball->vy);
        if (speed > MAX_SPEED) {
            float scale = MAX_SPEED / speed;
            ball->vx *= scale;
            ball->vy *= scale;
        }
        if (speed < MIN_SPEED && speed > 0.0f) {
            float scale = MIN_SPEED / speed;
            ball->vx *= scale;
            ball->vy *= scale;
        }

        // Update position
        ball->x += ball->vx;
        ball->y += ball->vy;

        // Check boundaries
        checkBoundaries(ball);
    }
}

// Detect collisions with tiles and update ownership
static void detectCollisions() {
    // Process each ball
    for (int ballIdx = 0; ballIdx < NUM_BALLS; ballIdx++) {
        Ball ball = balls[ballIdx];

        // Parallel processing of tiles for this ball
        #pragma acc parallel loop present(ownership[0:GRID_SIZE])
        for (int tileIdx = 0; tileIdx < GRID_SIZE; tileIdx++) {
            // Calculate tile position
            int tileX = (tileIdx % GRID_WIDTH) * TILE_SIZE;
            int tileY = (tileIdx / GRID_WIDTH) * TILE_SIZE;

            // Ball bounding box
            float ballLeft = ball.x - TILE_SIZE / 2.0f;
            float ballRight = ball.x + TILE_SIZE / 2.0f;
            float ballTop = ball.y - TILE_SIZE / 2.0f;
            float ballBottom = ball.y + TILE_SIZE / 2.0f;

            // Tile bounding box
            float tileLeft = tileX;
            float tileRight = tileX + TILE_SIZE;
            float tileTop = tileY;
            float tileBottom = tileY + TILE_SIZE;

            // Check collision
            if (ballRight > tileLeft && ballLeft < tileRight &&
                ballBottom > tileTop && ballTop < tileBottom) {

                // Check if tile belongs to opposite team
                if (ownership[tileIdx] != ball.team) {
                    // Capture tile atomically
                    #pragma acc atomic write
                    ownership[tileIdx] = ball.team;
                }
            }
        }

        // Handle bouncing (done on host to avoid race conditions)
        // Check collision for bounce calculation
        int tileX = ((int)ball.x / TILE_SIZE) * TILE_SIZE;
        int tileY = ((int)ball.y / TILE_SIZE) * TILE_SIZE;
        int tileIdx = (tileY / TILE_SIZE) * GRID_WIDTH + (tileX / TILE_SIZE);

        if (tileIdx >= 0 && tileIdx < GRID_SIZE) {
            // Calculate bounce direction
            float dx = ball.x - (tileX + TILE_SIZE / 2.0f);
            float dy = ball.y - (tileY + TILE_SIZE / 2.0f);

            if (fabsf(dx) > fabsf(dy)) {
                balls[ballIdx].vx = -balls[ballIdx].vx;
            } else {
                balls[ballIdx].vy = -balls[ballIdx].vy;
            }
        }
    }
}

// Compute scores using parallel reduction
static void computeScores() {
    int day = 0, night = 0;

    #pragma acc parallel loop reduction(+:day,night) present(ownership[0:GRID_SIZE])
    for (int i = 0; i < GRID_SIZE; i++) {
        if (ownership[i] == 0) {
            day++;
        } else {
            night++;
        }
    }

    *dayScore = day;
    *nightScore = night;
}

// Host functions
void initializePongWars(AcceleratorBackend backend) {
    // Initialize backend
    initBackend(backend);

    // Allocate memory
    balls = (Ball*)malloc(NUM_BALLS * sizeof(Ball));
    ownership = (int*)malloc(GRID_SIZE * sizeof(int));
    dayScore = (int*)malloc(sizeof(int));
    nightScore = (int*)malloc(sizeof(int));
    randSeeds = (unsigned int*)malloc(NUM_BALLS * sizeof(unsigned int));

    if (!balls || !ownership || !dayScore || !nightScore || !randSeeds) {
        fprintf(stderr, "Error: Failed to allocate memory\n");
        exit(EXIT_FAILURE);
    }

    // Initialize random seeds
    srand(time(NULL));
    for (int i = 0; i < NUM_BALLS; i++) {
        randSeeds[i] = rand();
    }

    // Copy data to device (if using accelerator)
    #pragma acc enter data copyin(balls[0:NUM_BALLS], ownership[0:GRID_SIZE], \
                                   dayScore[0:1], nightScore[0:1], randSeeds[0:NUM_BALLS])

    // Reset simulation
    resetSimulation();

    printf("Pong Wars initialized with %s backend\n", getBackendName());
}

void cleanupPongWars() {
    if (balls || ownership || dayScore || nightScore || randSeeds) {
        // Remove data from device
        #pragma acc exit data delete(balls[0:NUM_BALLS], ownership[0:GRID_SIZE], \
                                      dayScore[0:1], nightScore[0:1], randSeeds[0:NUM_BALLS])
    }

    // Free memory
    if (balls) free(balls);
    if (ownership) free(ownership);
    if (dayScore) free(dayScore);
    if (nightScore) free(nightScore);
    if (randSeeds) free(randSeeds);

    balls = NULL;
    ownership = NULL;
    dayScore = NULL;
    nightScore = NULL;
    randSeeds = NULL;

    // Cleanup backend
    cleanupBackend();
}

void resetSimulation() {
    // Initialize ownership (left half = 0/day, right half = 1/night)
    for (int i = 0; i < GRID_SIZE; i++) {
        ownership[i] = (i % GRID_WIDTH) < (GRID_WIDTH / 2) ? 0 : 1;
    }

    // Initialize balls
    // Ball 0 - night team
    balls[0].x = CANVAS_WIDTH / 4.0f;
    balls[0].y = CANVAS_HEIGHT / 2.0f;
    balls[0].vx = 8.0f;
    balls[0].vy = -8.0f;
    balls[0].team = 1; // night

    // Ball 1 - day team
    balls[1].x = (CANVAS_WIDTH / 4.0f) * 3.0f;
    balls[1].y = CANVAS_HEIGHT / 2.0f;
    balls[1].vx = -8.0f;
    balls[1].vy = 8.0f;
    balls[1].team = 0; // day

    // Update device memory
    #pragma acc update device(balls[0:NUM_BALLS], ownership[0:GRID_SIZE])
}

void updateSimulation() {
    // Update ball physics
    updateBalls();

    // Detect collisions and update ownership
    detectCollisions();

    // Update device changes back to host for ball positions
    #pragma acc update self(balls[0:NUM_BALLS])
}

void getGridData(int* gridData) {
    #pragma acc update self(ownership[0:GRID_SIZE])
    memcpy(gridData, ownership, GRID_SIZE * sizeof(int));
}

void getBallData(Ball* ballData) {
    #pragma acc update self(balls[0:NUM_BALLS])
    memcpy(ballData, balls, NUM_BALLS * sizeof(Ball));
}

void getScores(int* day, int* night) {
    // Compute scores on device
    computeScores();

    // Copy results
    *day = *dayScore;
    *night = *nightScore;
}

void setColors(Color day, Color night) {
    dayColor = day;
    nightColor = night;
}
