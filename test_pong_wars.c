#include "pong_wars.h"
#include "backend_config.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

// Test result tracking
int tests_passed = 0;
int tests_failed = 0;

// Helper macros for testing
#define TEST_START(name) printf("\n[TEST] %s\n", name);
#define ASSERT_EQ(expected, actual, msg) \
    do { \
        if ((expected) == (actual)) { \
            printf("  ✓ %s\n", msg); \
            tests_passed++; \
        } else { \
            printf("  ✗ %s (expected: %d, got: %d)\n", msg, (int)(expected), (int)(actual)); \
            tests_failed++; \
        } \
    } while(0)

#define ASSERT_TRUE(condition, msg) \
    do { \
        if (condition) { \
            printf("  ✓ %s\n", msg); \
            tests_passed++; \
        } else { \
            printf("  ✗ %s (condition failed)\n", msg); \
            tests_failed++; \
        } \
    } while(0)

#define ASSERT_FLOAT_EQ(expected, actual, epsilon, msg) \
    do { \
        if (fabsf((expected) - (actual)) < (epsilon)) { \
            printf("  ✓ %s\n", msg); \
            tests_passed++; \
        } else { \
            printf("  ✗ %s (expected: %.2f, got: %.2f)\n", msg, (expected), (actual)); \
            tests_failed++; \
        } \
    } while(0)

// Test initialization
void testInitialization() {
    TEST_START("Initialization");

    int* gridData = (int*)malloc(GRID_SIZE * sizeof(int));
    getGridData(gridData);

    // Check left half is day (0), right half is night (1)
    int leftHalfCorrect = 1;
    int rightHalfCorrect = 1;

    for (int i = 0; i < GRID_SIZE; i++) {
        int col = i % GRID_WIDTH;
        if (col < GRID_WIDTH / 2) {
            if (gridData[i] != 0) leftHalfCorrect = 0;
        } else {
            if (gridData[i] != 1) rightHalfCorrect = 0;
        }
    }

    ASSERT_TRUE(leftHalfCorrect, "Left half of grid is day territory");
    ASSERT_TRUE(rightHalfCorrect, "Right half of grid is night territory");

    free(gridData);
}

// Test ball initialization
void testBallInitialization() {
    TEST_START("Ball Initialization");

    Ball* ballData = (Ball*)malloc(NUM_BALLS * sizeof(Ball));
    getBallData(ballData);

    // Ball 0 (night team)
    ASSERT_FLOAT_EQ(CANVAS_WIDTH / 4.0f, ballData[0].x, 1.0f, "Ball 0 X position");
    ASSERT_FLOAT_EQ(CANVAS_HEIGHT / 2.0f, ballData[0].y, 1.0f, "Ball 0 Y position");
    ASSERT_EQ(1, ballData[0].team, "Ball 0 team (night)");

    // Ball 1 (day team)
    ASSERT_FLOAT_EQ((CANVAS_WIDTH / 4.0f) * 3.0f, ballData[1].x, 1.0f, "Ball 1 X position");
    ASSERT_FLOAT_EQ(CANVAS_HEIGHT / 2.0f, ballData[1].y, 1.0f, "Ball 1 Y position");
    ASSERT_EQ(0, ballData[1].team, "Ball 1 team (day)");

    free(ballData);
}

// Test score computation
void testScoreComputation() {
    TEST_START("Score Computation");

    int dayScore, nightScore;
    getScores(&dayScore, &nightScore);

    // Initially, each side should have half the grid
    int expectedScore = GRID_SIZE / 2;

    ASSERT_EQ(expectedScore, dayScore, "Initial day score");
    ASSERT_EQ(expectedScore, nightScore, "Initial night score");
    ASSERT_EQ(GRID_SIZE, dayScore + nightScore, "Total score equals grid size");
}

// Test ball updates
void testBallUpdates() {
    TEST_START("Ball Updates");

    Ball* ballData = (Ball*)malloc(NUM_BALLS * sizeof(Ball));
    getBallData(ballData);

    float initialX0 = ballData[0].x;
    float initialY0 = ballData[0].y;
    float initialX1 = ballData[1].x;
    float initialY1 = ballData[1].y;

    // Run simulation for a few steps
    for (int i = 0; i < 10; i++) {
        updateSimulation();
    }

    getBallData(ballData);

    // Balls should have moved
    ASSERT_TRUE(ballData[0].x != initialX0 || ballData[0].y != initialY0,
                "Ball 0 position changed");
    ASSERT_TRUE(ballData[1].x != initialX1 || ballData[1].y != initialY1,
                "Ball 1 position changed");

    // Balls should stay within bounds
    ASSERT_TRUE(ballData[0].x >= 0 && ballData[0].x <= CANVAS_WIDTH,
                "Ball 0 X within bounds");
    ASSERT_TRUE(ballData[0].y >= 0 && ballData[0].y <= CANVAS_HEIGHT,
                "Ball 0 Y within bounds");
    ASSERT_TRUE(ballData[1].x >= 0 && ballData[1].x <= CANVAS_WIDTH,
                "Ball 1 X within bounds");
    ASSERT_TRUE(ballData[1].y >= 0 && ballData[1].y <= CANVAS_HEIGHT,
                "Ball 1 Y within bounds");

    // Check speed is within limits
    float speed0 = sqrtf(ballData[0].vx * ballData[0].vx + ballData[0].vy * ballData[0].vy);
    float speed1 = sqrtf(ballData[1].vx * ballData[1].vx + ballData[1].vy * ballData[1].vy);

    ASSERT_TRUE(speed0 >= MIN_SPEED - 0.1f && speed0 <= MAX_SPEED + 0.1f,
                "Ball 0 speed within limits");
    ASSERT_TRUE(speed1 >= MIN_SPEED - 0.1f && speed1 <= MAX_SPEED + 0.1f,
                "Ball 1 speed within limits");

    free(ballData);
}

// Test territory changes
void testTerritoryChanges() {
    TEST_START("Territory Changes");

    int* gridDataBefore = (int*)malloc(GRID_SIZE * sizeof(int));
    getGridData(gridDataBefore);

    // Run simulation for many steps to ensure collisions occur
    for (int i = 0; i < 1000; i++) {
        updateSimulation();
    }

    int* gridDataAfter = (int*)malloc(GRID_SIZE * sizeof(int));
    getGridData(gridDataAfter);

    // Territory should have changed
    int territoryChanged = 0;
    for (int i = 0; i < GRID_SIZE; i++) {
        if (gridDataBefore[i] != gridDataAfter[i]) {
            territoryChanged = 1;
            break;
        }
    }

    ASSERT_TRUE(territoryChanged, "Territory ownership changed after simulation");

    // Scores should still sum to grid size
    int dayScore, nightScore;
    getScores(&dayScore, &nightScore);
    ASSERT_EQ(GRID_SIZE, dayScore + nightScore, "Total score still equals grid size");

    free(gridDataBefore);
    free(gridDataAfter);
}

// Test reset functionality
void testReset() {
    TEST_START("Reset Functionality");

    // Run simulation to change state
    for (int i = 0; i < 500; i++) {
        updateSimulation();
    }

    // Reset
    resetSimulation();

    // Check grid is back to initial state
    int* gridData = (int*)malloc(GRID_SIZE * sizeof(int));
    getGridData(gridData);

    int leftHalfCorrect = 1;
    int rightHalfCorrect = 1;

    for (int i = 0; i < GRID_SIZE; i++) {
        int col = i % GRID_WIDTH;
        if (col < GRID_WIDTH / 2) {
            if (gridData[i] != 0) leftHalfCorrect = 0;
        } else {
            if (gridData[i] != 1) rightHalfCorrect = 0;
        }
    }

    ASSERT_TRUE(leftHalfCorrect, "After reset: Left half is day territory");
    ASSERT_TRUE(rightHalfCorrect, "After reset: Right half is night territory");

    // Check balls are back to initial positions
    Ball* ballData = (Ball*)malloc(NUM_BALLS * sizeof(Ball));
    getBallData(ballData);

    ASSERT_FLOAT_EQ(CANVAS_WIDTH / 4.0f, ballData[0].x, 1.0f, "After reset: Ball 0 X position");
    ASSERT_FLOAT_EQ(CANVAS_HEIGHT / 2.0f, ballData[0].y, 1.0f, "After reset: Ball 0 Y position");
    ASSERT_FLOAT_EQ((CANVAS_WIDTH / 4.0f) * 3.0f, ballData[1].x, 1.0f, "After reset: Ball 1 X position");
    ASSERT_FLOAT_EQ(CANVAS_HEIGHT / 2.0f, ballData[1].y, 1.0f, "After reset: Ball 1 Y position");

    free(gridData);
    free(ballData);
}

// Test color setting
void testColorSetting() {
    TEST_START("Color Setting");

    Color testDayColor = {0.5f, 0.7f, 0.9f};
    Color testNightColor = {0.1f, 0.2f, 0.3f};

    setColors(testDayColor, testNightColor);

    // This test just verifies the function doesn't crash
    ASSERT_TRUE(1, "setColors() executed without error");
}

// Test long-running simulation stability
void testStability() {
    TEST_START("Long-Running Stability");

    resetSimulation();

    // Run for many iterations
    const int iterations = 5000;
    for (int i = 0; i < iterations; i++) {
        updateSimulation();
    }

    // Verify balls are still valid
    Ball* ballData = (Ball*)malloc(NUM_BALLS * sizeof(Ball));
    getBallData(ballData);

    for (int i = 0; i < NUM_BALLS; i++) {
        ASSERT_TRUE(!isnan(ballData[i].x) && !isinf(ballData[i].x),
                    "Ball position X is finite");
        ASSERT_TRUE(!isnan(ballData[i].y) && !isinf(ballData[i].y),
                    "Ball position Y is finite");
        ASSERT_TRUE(!isnan(ballData[i].vx) && !isinf(ballData[i].vx),
                    "Ball velocity X is finite");
        ASSERT_TRUE(!isnan(ballData[i].vy) && !isinf(ballData[i].vy),
                    "Ball velocity Y is finite");
    }

    // Verify scores are still valid
    int dayScore, nightScore;
    getScores(&dayScore, &nightScore);

    ASSERT_TRUE(dayScore >= 0 && dayScore <= GRID_SIZE, "Day score in valid range");
    ASSERT_TRUE(nightScore >= 0 && nightScore <= GRID_SIZE, "Night score in valid range");
    ASSERT_EQ(GRID_SIZE, dayScore + nightScore, "Scores sum to grid size");

    free(ballData);
}

// Run tests with a specific backend
void runTestsWithBackend(AcceleratorBackend backend) {
    const char* backendNames[] = {"OpenACC/CUDA", "OpenACC/Metal", "OpenACC/Vulkan", "CPU"};

    printf("\n");
    printf("=================================================\n");
    printf("  Testing with %s backend\n", backendNames[backend]);
    printf("=================================================\n");

    // Initialize with specific backend
    initializePongWars(backend);

    printf("\nGrid Configuration:\n");
    printf("  Canvas: %dx%d pixels\n", CANVAS_WIDTH, CANVAS_HEIGHT);
    printf("  Grid: %dx%d tiles\n", GRID_WIDTH, GRID_HEIGHT);
    printf("  Total tiles: %d\n", GRID_SIZE);
    printf("  Tile size: %d pixels\n", TILE_SIZE);
    printf("  Number of balls: %d\n", NUM_BALLS);
    printf("  Backend: %s\n", getBackendName());

    // Run all tests
    testInitialization();
    testBallInitialization();
    testScoreComputation();
    testBallUpdates();
    testTerritoryChanges();
    testReset();
    testColorSetting();
    testStability();

    // Cleanup
    cleanupPongWars();
}

int main(int argc, char** argv) {
    printf("=================================================\n");
    printf("  Dynamic Pong Wars - Multi-Backend Test Suite\n");
    printf("=================================================\n");

    // Determine which backend to test
    AcceleratorBackend backend = selectBackendFromEnv();

    // Allow command-line override
    if (argc > 1) {
        backend = parseBackendFromString(argv[1]);
    }

    // List available backends
    listAvailableBackends();

    // Run tests
    runTestsWithBackend(backend);

    // Print summary
    printf("\n=================================================\n");
    printf("  Test Results for %s\n", getBackendName());
    printf("=================================================\n");
    printf("  Passed: %d\n", tests_passed);
    printf("  Failed: %d\n", tests_failed);
    printf("  Total:  %d\n", tests_passed + tests_failed);

    if (tests_failed == 0) {
        printf("\n  ✓ All tests passed!\n");
        printf("=================================================\n");
        return EXIT_SUCCESS;
    } else {
        printf("\n  ✗ Some tests failed!\n");
        printf("=================================================\n");
        return EXIT_FAILURE;
    }
}
