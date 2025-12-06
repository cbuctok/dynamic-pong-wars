#include "backend_config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#ifdef _OPENACC
#include <openacc.h>
#endif

// Global backend configuration
BackendConfig g_backend_config = {
    BACKEND_CPU,
    "CPU",
    "CPU fallback (no acceleration)",
    true
};

void initBackend(AcceleratorBackend backend) {
    g_backend_config.backend = backend;

    switch (backend) {
        case BACKEND_OPENACC_CUDA:
            g_backend_config.name = "OpenACC/CUDA";
            g_backend_config.description = "OpenACC with NVIDIA CUDA backend";
#ifdef _OPENACC
            acc_set_device_type(acc_device_nvidia);
            g_backend_config.available = (acc_get_num_devices(acc_device_nvidia) > 0);
#else
            g_backend_config.available = false;
#endif
            break;

        case BACKEND_OPENACC_METAL:
            g_backend_config.name = "OpenACC/Metal";
            g_backend_config.description = "OpenACC with Apple Metal backend";
#ifdef _OPENACC
#ifdef __APPLE__
            // Note: OpenACC Metal support is limited; this is a placeholder
            // Most OpenACC compilers on macOS will use CPU or CUDA via external GPU
            g_backend_config.available = false;  // Not widely supported yet
#else
            g_backend_config.available = false;
#endif
#else
            g_backend_config.available = false;
#endif
            break;

        case BACKEND_OPENACC_VULKAN:
            g_backend_config.name = "OpenACC/Vulkan";
            g_backend_config.description = "OpenACC with Vulkan backend";
#ifdef _OPENACC
            // Note: OpenACC Vulkan support is experimental in some compilers
            g_backend_config.available = false;  // Limited support
#else
            g_backend_config.available = false;
#endif
            break;

        case BACKEND_CPU:
            g_backend_config.name = "CPU";
            g_backend_config.description = "CPU fallback (OpenMP multi-threading)";
            g_backend_config.available = true;
            break;
    }

    if (g_backend_config.available) {
        printf("Backend initialized: %s\n", g_backend_config.name);
        printf("  Description: %s\n", g_backend_config.description);
    } else {
        printf("Warning: Backend %s is not available, falling back to CPU\n",
               g_backend_config.name);
        // Fallback to CPU
        g_backend_config.backend = BACKEND_CPU;
        g_backend_config.name = "CPU";
        g_backend_config.description = "CPU fallback (OpenMP multi-threading)";
        g_backend_config.available = true;
    }
}

void cleanupBackend() {
    // Cleanup any backend-specific resources
#ifdef _OPENACC
    acc_shutdown(acc_get_device_type());
#endif
}

const char* getBackendName() {
    return g_backend_config.name;
}

const char* getBackendDescription() {
    return g_backend_config.description;
}

bool isBackendAvailable(AcceleratorBackend backend) {
    switch (backend) {
        case BACKEND_OPENACC_CUDA:
#ifdef _OPENACC
            return (acc_get_num_devices(acc_device_nvidia) > 0);
#else
            return false;
#endif

        case BACKEND_OPENACC_METAL:
            // Metal support in OpenACC is very limited
            return false;

        case BACKEND_OPENACC_VULKAN:
            // Vulkan support in OpenACC is experimental
            return false;

        case BACKEND_CPU:
            return true;

        default:
            return false;
    }
}

void listAvailableBackends() {
    printf("\nAvailable backends:\n");
    printf("  CPU        - CPU fallback (always available)\n");

#ifdef _OPENACC
    int num_cuda = acc_get_num_devices(acc_device_nvidia);
    if (num_cuda > 0) {
        printf("  CUDA       - NVIDIA CUDA via OpenACC (%d device%s)\n",
               num_cuda, num_cuda > 1 ? "s" : "");
    }

    // Check for other devices
    int num_radeon = acc_get_num_devices(acc_device_radeon);
    if (num_radeon > 0) {
        printf("  RADEON     - AMD Radeon via OpenACC (%d device%s)\n",
               num_radeon, num_radeon > 1 ? "s" : "");
    }
#endif

    printf("\nNote: Metal and Vulkan backends have limited OpenACC compiler support.\n");
    printf("      Use CPU or CUDA backends for best compatibility.\n");
}

AcceleratorBackend selectBackendFromEnv() {
    const char* backend_env = getenv("PONG_BACKEND");
    if (backend_env) {
        return parseBackendFromString(backend_env);
    }

    // Auto-detect best available backend
#ifdef _OPENACC
    if (acc_get_num_devices(acc_device_nvidia) > 0) {
        return BACKEND_OPENACC_CUDA;
    }
#endif

    return BACKEND_CPU;
}

AcceleratorBackend parseBackendFromString(const char* str) {
    if (strcasecmp(str, "cuda") == 0 || strcasecmp(str, "openacc-cuda") == 0) {
        return BACKEND_OPENACC_CUDA;
    } else if (strcasecmp(str, "metal") == 0 || strcasecmp(str, "openacc-metal") == 0) {
        return BACKEND_OPENACC_METAL;
    } else if (strcasecmp(str, "vulkan") == 0 || strcasecmp(str, "openacc-vulkan") == 0) {
        return BACKEND_OPENACC_VULKAN;
    } else if (strcasecmp(str, "cpu") == 0) {
        return BACKEND_CPU;
    }

    // Default to CPU if unknown
    fprintf(stderr, "Warning: Unknown backend '%s', defaulting to CPU\n", str);
    return BACKEND_CPU;
}
