#include "cpu_logic.h"

void cpu_simulation_step(const std::vector<uint8_t>& input, std::vector<uint8_t>& output, int width, int height, bool isToroidal) {
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            
            int idx = y * width + x;
            int neighbors = 0;

            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (dx == 0 && dy == 0) continue;

                    int nx = x + dx;
                    int ny = y + dy;

                    if (isToroidal) {
                        nx = (nx + width) % width;
                        ny = (ny + height) % height;
                        neighbors += input[ny * width + nx];
                    } else {
                        if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                            neighbors += input[ny * width + nx];
                        }
                    }
                }
            }

            // Règles du jeu
            uint8_t cell = input[idx];
            uint8_t new_cell = 0;

            if (cell == 1 && (neighbors == 2 || neighbors == 3)) {
                new_cell = 1;
            } else if (cell == 0 && neighbors == 3) {
                new_cell = 1;
            }

            output[idx] = new_cell;
        }
    }
}