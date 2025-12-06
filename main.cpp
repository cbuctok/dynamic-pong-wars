#include "pong_wars.h"
#include "backend_config.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

// Window dimensions
const int WINDOW_WIDTH = CANVAS_WIDTH;
const int WINDOW_HEIGHT = CANVAS_HEIGHT + 100; // Extra space for score display

// Global state
static bool isPlaying = true;
static Color dayColor = {1.0f, 1.0f, 1.0f};
static Color nightColor = {0.0f, 0.0f, 0.0f};
static int iteration = 0;

// Helper function to draw a filled rectangle
void drawRect(float x, float y, float width, float height, Color color) {
    glColor3f(color.r, color.g, color.b);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + width, y);
    glVertex2f(x + width, y + height);
    glVertex2f(x, y + height);
    glEnd();
}

// Helper function to draw a filled circle
void drawCircle(float cx, float cy, float radius, Color color) {
    const int segments = 32;
    glColor3f(color.r, color.g, color.b);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= segments; i++) {
        float angle = 2.0f * M_PI * i / segments;
        float x = cx + radius * cosf(angle);
        float y = cy + radius * sinf(angle);
        glVertex2f(x, y);
    }
    glEnd();
}

// Render the current state
void render() {
    glClear(GL_COLOR_BUFFER_BIT);

    // Get data from GPU
    int* gridData = new int[GRID_SIZE];
    Ball* ballData = new Ball[NUM_BALLS];
    int dayScore, nightScore;

    getGridData(gridData);
    getBallData(ballData);
    getScores(&dayScore, &nightScore);

    // Draw grid tiles
    for (int i = 0; i < GRID_SIZE; i++) {
        int x = (i % GRID_WIDTH) * TILE_SIZE;
        int y = (i / GRID_WIDTH) * TILE_SIZE;
        Color tileColor = (gridData[i] == 0) ? dayColor : nightColor;
        drawRect(x, y, TILE_SIZE, TILE_SIZE, tileColor);
    }

    // Draw balls
    for (int i = 0; i < NUM_BALLS; i++) {
        Color ballColor = (ballData[i].team == 0) ? dayColor : nightColor;
        drawCircle(ballData[i].x, ballData[i].y, TILE_SIZE / 2.0f, ballColor);
    }

    // Draw score display background
    Color scoreBarColor = {0.0f, 0.0f, 0.0f};
    drawRect(0, CANVAS_HEIGHT, WINDOW_WIDTH, 100, scoreBarColor);

    delete[] gridData;
    delete[] ballData;
}

// Keyboard callback
void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        switch (key) {
            case GLFW_KEY_SPACE:
                isPlaying = !isPlaying;
                break;
            case GLFW_KEY_R:
                resetSimulation();
                iteration = 0;
                break;
            case GLFW_KEY_ESCAPE:
            case GLFW_KEY_Q:
                glfwSetWindowShouldClose(window, GLFW_TRUE);
                break;
        }
    }
}

// Error callback for GLFW
void errorCallback(int error, const char* description) {
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

int main(int argc, char** argv) {
    // Select backend
    AcceleratorBackend backend = selectBackendFromEnv();

    // Allow command-line override
    if (argc > 1) {
        backend = parseBackendFromString(argv[1]);
    }

    // Initialize GLFW
    glfwSetErrorCallback(errorCallback);
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return EXIT_FAILURE;
    }

    // Create window with backend name in title
    char windowTitle[256];
    const char* backendNames[] = {"OpenACC/CUDA", "OpenACC/Metal", "OpenACC/Vulkan", "CPU"};
    snprintf(windowTitle, sizeof(windowTitle), "Dynamic Pong Wars - %s", backendNames[backend]);

    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    GLFWwindow* window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT,
                                           windowTitle, NULL, NULL);
    if (!window) {
        fprintf(stderr, "Failed to create GLFW window\n");
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, keyCallback);
    glfwSwapInterval(1); // Enable vsync

    // Initialize GLEW
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        fprintf(stderr, "Failed to initialize GLEW\n");
        return EXIT_FAILURE;
    }

    // Setup OpenGL viewport and projection
    glViewport(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WINDOW_WIDTH, WINDOW_HEIGHT, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Clear background
    glClearColor(0.5f, 0.5f, 0.5f, 1.0f);

    // Initialize simulation with selected backend
    printf("Initializing Pong Wars...\n");
    printf("Controls:\n");
    printf("  SPACE - Play/Pause\n");
    printf("  R - Reset\n");
    printf("  Q/ESC - Quit\n");
    printf("\n");

    // List available backends
    listAvailableBackends();
    printf("\n");

    initializePongWars(backend);
    setColors(dayColor, nightColor);

    // Main loop
    while (!glfwWindowShouldClose(window)) {
        // Update simulation
        if (isPlaying) {
            updateSimulation();
            iteration++;

            if (iteration % 1000 == 0) {
                int dayScore, nightScore;
                getScores(&dayScore, &nightScore);
                printf("Iteration: %d | Day: %d | Night: %d\n",
                       iteration, dayScore, nightScore);
            }
        }

        // Render
        render();

        // Swap buffers and poll events
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup
    cleanupPongWars();
    glfwDestroyWindow(window);
    glfwTerminate();

    printf("Simulation ended at iteration %d\n", iteration);
    return EXIT_SUCCESS;
}
