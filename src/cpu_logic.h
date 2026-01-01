#pragma once
#include <vector>
#include <cstdint>

// La version CPU du Kernel
void cpu_simulation_step(
    const std::vector<uint8_t>& input, 
    std::vector<uint8_t>& output, 
    int width, 
    int height, 
    bool isToroidal
);