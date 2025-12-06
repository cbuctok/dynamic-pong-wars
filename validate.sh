#!/bin/bash
# Validation script for Dynamic Pong Wars CUDA implementation
# This script validates the code structure without requiring CUDA

echo "================================================="
echo "  Dynamic Pong Wars - Code Validation"
echo "================================================="
echo ""

# Color codes
GREEN='\033[0;32m'
RED='\033[0;31m'
NC='\033[0m' # No Color

passed=0
failed=0

check_file() {
    if [ -f "$1" ]; then
        echo -e "${GREEN}✓${NC} File exists: $1"
        ((passed++))
    else
        echo -e "${RED}✗${NC} File missing: $1"
        ((failed++))
    fi
}

check_content() {
    if grep -q "$2" "$1"; then
        echo -e "${GREEN}✓${NC} $3"
        ((passed++))
    else
        echo -e "${RED}✗${NC} $3"
        ((failed++))
    fi
}

echo "Checking required files..."
check_file "pong_wars.cu"
check_file "pong_wars.cuh"
check_file "main.cpp"
check_file "test_pong_wars.cu"
check_file "Makefile"
check_file "README.md"

echo ""
echo "Checking CUDA kernel implementations..."
check_content "pong_wars.cu" "updateBallsKernel" "updateBallsKernel defined"
check_content "pong_wars.cu" "detectCollisionsKernel" "detectCollisionsKernel defined"
check_content "pong_wars.cu" "computeScoresKernel" "computeScoresKernel defined"
check_content "pong_wars.cu" "initRandomStates" "initRandomStates defined"

echo ""
echo "Checking host functions..."
check_content "pong_wars.cu" "initializePongWars" "initializePongWars defined"
check_content "pong_wars.cu" "cleanupPongWars" "cleanupPongWars defined"
check_content "pong_wars.cu" "updateSimulation" "updateSimulation defined"
check_content "pong_wars.cu" "resetSimulation" "resetSimulation defined"
check_content "pong_wars.cu" "getScores" "getScores defined"

echo ""
echo "Checking test coverage..."
check_content "test_pong_wars.cu" "testInitialization" "Initialization test"
check_content "test_pong_wars.cu" "testBallInitialization" "Ball initialization test"
check_content "test_pong_wars.cu" "testScoreComputation" "Score computation test"
check_content "test_pong_wars.cu" "testBallUpdates" "Ball updates test"
check_content "test_pong_wars.cu" "testTerritoryChanges" "Territory changes test"
check_content "test_pong_wars.cu" "testReset" "Reset functionality test"
check_content "test_pong_wars.cu" "testStability" "Stability test"

echo ""
echo "Checking constants..."
check_content "pong_wars.cuh" "TILE_SIZE" "TILE_SIZE defined"
check_content "pong_wars.cuh" "CANVAS_WIDTH" "CANVAS_WIDTH defined"
check_content "pong_wars.cuh" "CANVAS_HEIGHT" "CANVAS_HEIGHT defined"
check_content "pong_wars.cuh" "NUM_BALLS" "NUM_BALLS defined"
check_content "pong_wars.cuh" "MAX_SPEED" "MAX_SPEED defined"
check_content "pong_wars.cuh" "MIN_SPEED" "MIN_SPEED defined"

echo ""
echo "Checking data structures..."
check_content "pong_wars.cuh" "struct Ball" "Ball structure defined"
check_content "pong_wars.cuh" "struct Color" "Color structure defined"

echo ""
echo "Checking build configuration..."
check_content "Makefile" "test:" "Test target in Makefile"
check_content "Makefile" "NVCC" "NVCC compiler specified"
check_content "Makefile" "arch=sm_60" "CUDA architecture specified"

echo ""
echo "Checking code quality..."

# Check for proper memory management
if grep -q "cudaMalloc" pong_wars.cu && grep -q "cudaFree" pong_wars.cu; then
    echo -e "${GREEN}✓${NC} CUDA memory management (malloc/free)"
    ((passed++))
else
    echo -e "${RED}✗${NC} CUDA memory management incomplete"
    ((failed++))
fi

# Check for error handling
if grep -q "CUDA_CHECK" pong_wars.cu; then
    echo -e "${GREEN}✓${NC} CUDA error checking implemented"
    ((passed++))
else
    echo -e "${RED}✗${NC} CUDA error checking missing"
    ((failed++))
fi

# Check for synchronization
if grep -q "cudaDeviceSynchronize" pong_wars.cu; then
    echo -e "${GREEN}✓${NC} CUDA synchronization present"
    ((passed++))
else
    echo -e "${RED}✗${NC} CUDA synchronization missing"
    ((failed++))
fi

# Count lines of code
echo ""
echo "Code metrics:"
wc -l pong_wars.cu pong_wars.cuh main.cpp test_pong_wars.cu | tail -1 | awk '{print "  Total lines: " $1}'
echo "  CUDA kernels: $(grep -c "__global__" pong_wars.cu)"
echo "  Test functions: $(grep -c "^void test" test_pong_wars.cu)"

echo ""
echo "================================================="
echo "  Validation Results"
echo "================================================="
echo "  Passed: $passed"
echo "  Failed: $failed"
echo "  Total:  $((passed + failed))"
echo ""

if [ $failed -eq 0 ]; then
    echo -e "${GREEN}✓ All validation checks passed!${NC}"
    echo ""
    echo "Note: This validates code structure only."
    echo "To run full CUDA tests, you need:"
    echo "  - NVIDIA GPU with CUDA support"
    echo "  - CUDA Toolkit installed"
    echo "  - Run: make test"
    echo "================================================="
    exit 0
else
    echo -e "${RED}✗ Some validation checks failed!${NC}"
    echo "================================================="
    exit 1
fi
