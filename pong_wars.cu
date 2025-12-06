#include "pong_wars.cuh"
#include <cuda_runtime.h>
#include <curand_kernel.h>
#include <stdio.h>
#include <math.h>

// Device memory
static Ball* d_balls = nullptr;
static int* d_ownership = nullptr;
static int* d_dayScore = nullptr;
static int* d_nightScore = nullptr;
static curandState* d_randStates = nullptr;

// Host memory
static Color h_dayColor = {1.0f, 1.0f, 1.0f};
static Color h_nightColor = {0.0f, 0.0f, 0.0f};

// Error checking macro
#define CUDA_CHECK(call) \
    do { \
        cudaError_t err = call; \
        if (err != cudaSuccess) { \
            fprintf(stderr, "CUDA error at %s:%d: %s\n", __FILE__, __LINE__, \
                    cudaGetErrorString(err)); \
            exit(EXIT_FAILURE); \
        } \
    } while(0)

// Initialize random states for each ball
__global__ void initRandomStates(curandState* states, unsigned long seed, int n) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < n) {
        curand_init(seed, idx, 0, &states[idx]);
    }
}

// Check boundaries and bounce balls
__device__ void checkBoundaries(Ball* ball) {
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
__global__ void updateBallsKernel(Ball* balls, int* ownership, int numBalls, curandState* states) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx >= numBalls) return;

    Ball* ball = &balls[idx];
    curandState* state = &states[idx];

    // Add random acceleration
    ball->vx += (curand_uniform(state) - 0.5f) * ACCELERATION;
    ball->vy += (curand_uniform(state) - 0.5f) * ACCELERATION;

    // Clamp speed
    float speed = sqrtf(ball->vx * ball->vx + ball->vy * ball->vy);
    if (speed > MAX_SPEED) {
        float scale = MAX_SPEED / speed;
        ball->vx *= scale;
        ball->vy *= scale;
    }
    if (speed < MIN_SPEED) {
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

// Detect collisions with tiles and update ownership
__global__ void detectCollisionsKernel(Ball* balls, int* ownership, int numBalls) {
    int ballIdx = blockIdx.x;
    int tileIdx = threadIdx.x + blockIdx.y * blockDim.x;

    if (ballIdx >= numBalls || tileIdx >= GRID_SIZE) return;

    Ball ball = balls[ballIdx];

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
            // Capture tile
            atomicExch(&ownership[tileIdx], ball.team);

            // Calculate bounce direction
            float dx = ball.x - (tileX + TILE_SIZE / 2.0f);
            float dy = ball.y - (tileY + TILE_SIZE / 2.0f);

            // Bounce (only first thread handles this to avoid race conditions)
            if (threadIdx.x == 0 && blockIdx.y == 0) {
                if (fabsf(dx) > fabsf(dy)) {
                    balls[ballIdx].vx = -balls[ballIdx].vx;
                } else {
                    balls[ballIdx].vy = -balls[ballIdx].vy;
                }
            }
        }
    }
}

// Compute scores using parallel reduction
__global__ void computeScoresKernel(int* ownership, int* dayScore, int* nightScore) {
    __shared__ int s_dayCount[256];
    __shared__ int s_nightCount[256];

    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    int tid = threadIdx.x;

    // Initialize shared memory
    s_dayCount[tid] = 0;
    s_nightCount[tid] = 0;

    // Count tiles
    if (idx < GRID_SIZE) {
        if (ownership[idx] == 0) {
            s_dayCount[tid] = 1;
        } else {
            s_nightCount[tid] = 1;
        }
    }

    __syncthreads();

    // Parallel reduction
    for (int stride = blockDim.x / 2; stride > 0; stride >>= 1) {
        if (tid < stride) {
            s_dayCount[tid] += s_dayCount[tid + stride];
            s_nightCount[tid] += s_nightCount[tid + stride];
        }
        __syncthreads();
    }

    // Write result
    if (tid == 0) {
        atomicAdd(dayScore, s_dayCount[0]);
        atomicAdd(nightScore, s_nightCount[0]);
    }
}

// Host functions
void initializePongWars() {
    // Allocate device memory
    CUDA_CHECK(cudaMalloc(&d_balls, NUM_BALLS * sizeof(Ball)));
    CUDA_CHECK(cudaMalloc(&d_ownership, GRID_SIZE * sizeof(int)));
    CUDA_CHECK(cudaMalloc(&d_dayScore, sizeof(int)));
    CUDA_CHECK(cudaMalloc(&d_nightScore, sizeof(int)));
    CUDA_CHECK(cudaMalloc(&d_randStates, NUM_BALLS * sizeof(curandState)));

    // Initialize random states
    initRandomStates<<<1, NUM_BALLS>>>(d_randStates, time(NULL), NUM_BALLS);
    CUDA_CHECK(cudaDeviceSynchronize());

    // Reset simulation
    resetSimulation();
}

void cleanupPongWars() {
    if (d_balls) cudaFree(d_balls);
    if (d_ownership) cudaFree(d_ownership);
    if (d_dayScore) cudaFree(d_dayScore);
    if (d_nightScore) cudaFree(d_nightScore);
    if (d_randStates) cudaFree(d_randStates);

    d_balls = nullptr;
    d_ownership = nullptr;
    d_dayScore = nullptr;
    d_nightScore = nullptr;
    d_randStates = nullptr;
}

void resetSimulation() {
    // Initialize ownership (left half = 0/day, right half = 1/night)
    int* h_ownership = new int[GRID_SIZE];
    for (int i = 0; i < GRID_SIZE; i++) {
        h_ownership[i] = (i % GRID_WIDTH) < (GRID_WIDTH / 2) ? 0 : 1;
    }
    CUDA_CHECK(cudaMemcpy(d_ownership, h_ownership, GRID_SIZE * sizeof(int), cudaMemcpyHostToDevice));
    delete[] h_ownership;

    // Initialize balls
    Ball h_balls[NUM_BALLS];

    // Ball 0 - night team
    h_balls[0].x = CANVAS_WIDTH / 4.0f;
    h_balls[0].y = CANVAS_HEIGHT / 2.0f;
    h_balls[0].vx = 8.0f;
    h_balls[0].vy = -8.0f;
    h_balls[0].team = 1; // night

    // Ball 1 - day team
    h_balls[1].x = (CANVAS_WIDTH / 4.0f) * 3.0f;
    h_balls[1].y = CANVAS_HEIGHT / 2.0f;
    h_balls[1].vx = -8.0f;
    h_balls[1].vy = 8.0f;
    h_balls[1].team = 0; // day

    CUDA_CHECK(cudaMemcpy(d_balls, h_balls, NUM_BALLS * sizeof(Ball), cudaMemcpyHostToDevice));
}

void updateSimulation() {
    // Update ball physics
    int blockSize = NUM_BALLS;
    int numBlocks = 1;
    updateBallsKernel<<<numBlocks, blockSize>>>(d_balls, d_ownership, NUM_BALLS, d_randStates);

    // Detect collisions (each ball checks all tiles)
    dim3 collisionBlocks(NUM_BALLS, (GRID_SIZE + 255) / 256);
    dim3 collisionThreads(256);
    detectCollisionsKernel<<<collisionBlocks, collisionThreads>>>(d_balls, d_ownership, NUM_BALLS);

    CUDA_CHECK(cudaDeviceSynchronize());
}

void getGridData(int* gridData) {
    CUDA_CHECK(cudaMemcpy(gridData, d_ownership, GRID_SIZE * sizeof(int), cudaMemcpyDeviceToHost));
}

void getBallData(Ball* ballData) {
    CUDA_CHECK(cudaMemcpy(ballData, d_balls, NUM_BALLS * sizeof(Ball), cudaMemcpyDeviceToHost));
}

void getScores(int* dayScore, int* nightScore) {
    // Reset scores
    int zero = 0;
    CUDA_CHECK(cudaMemcpy(d_dayScore, &zero, sizeof(int), cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaMemcpy(d_nightScore, &zero, sizeof(int), cudaMemcpyHostToDevice));

    // Compute scores
    int blockSize = 256;
    int numBlocks = (GRID_SIZE + blockSize - 1) / blockSize;
    computeScoresKernel<<<numBlocks, blockSize>>>(d_ownership, d_dayScore, d_nightScore);

    // Copy back
    CUDA_CHECK(cudaMemcpy(dayScore, d_dayScore, sizeof(int), cudaMemcpyDeviceToHost));
    CUDA_CHECK(cudaMemcpy(nightScore, d_nightScore, sizeof(int), cudaMemcpyDeviceToHost));
}

void setColors(Color dayColor, Color nightColor) {
    h_dayColor = dayColor;
    h_nightColor = nightColor;
}
