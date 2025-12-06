#ifndef BACKEND_CONFIG_H
#define BACKEND_CONFIG_H

#include <stdbool.h>

// Backend types
typedef enum {
    BACKEND_OPENACC_CUDA,   // OpenACC with CUDA backend
    BACKEND_OPENACC_METAL,  // OpenACC with Metal backend (macOS)
    BACKEND_OPENACC_VULKAN, // OpenACC with Vulkan backend
    BACKEND_CPU             // CPU fallback (no acceleration)
} AcceleratorBackend;

// Backend configuration
typedef struct {
    AcceleratorBackend backend;
    const char* name;
    const char* description;
    bool available;
} BackendConfig;

// Global backend configuration
extern BackendConfig g_backend_config;

// Backend initialization and query functions
void initBackend(AcceleratorBackend backend);
void cleanupBackend();
const char* getBackendName();
const char* getBackendDescription();
bool isBackendAvailable(AcceleratorBackend backend);
void listAvailableBackends();

// Backend selection from environment or command line
AcceleratorBackend selectBackendFromEnv();
AcceleratorBackend parseBackendFromString(const char* str);

#endif // BACKEND_CONFIG_H
