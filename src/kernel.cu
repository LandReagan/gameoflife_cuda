#include "gpu_wrapper.h"
#include <cuda_runtime.h>
#include <device_launch_parameters.h>
#include <curand_kernel.h> // Pour l'aléatoire

// 1. KERNEL D'INITIALISATION
// On utilise curand (librairie aléatoire CUDA) pour remplir la grille au début
__global__ void init_grid_kernel(uint8_t* grid, int width, int height, unsigned long long seed) {
    int x = blockIdx.x * blockDim.x + threadIdx.x;
    int y = blockIdx.y * blockDim.y + threadIdx.y;
    int idx = y * width + x;

    if (x < width && y < height) {
        // Initialisation simple d'un générateur pseudo-aléatoire
        curandState state;
        curand_init(seed, idx, 0, &state);
        
        // 50% de chance d'être vivant (1) ou mort (0) -> on peut ajuster > 0.5f pour moins de densité
        float rand = curand_uniform(&state); 
        grid[idx] = (rand > 0.5f) ? 1 : 0;
    }
}

// 2. KERNEL DE SIMULATION (La logique du jeu)
__global__ void game_of_life_kernel(const uint8_t* d_in, uint8_t* d_out, int width, int height, bool isToroidal) {
    int x = blockIdx.x * blockDim.x + threadIdx.x;
    int y = blockIdx.y * blockDim.y + threadIdx.y;

    if (x >= width || y >= height) return;

    int idx = y * width + x;
    int neighbors = 0;

    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0) continue;

            int nx = x + dx;
            int ny = y + dy;

            if (isToroidal) {
                // Mode Tore (boucle)
                nx = (nx + width) % width;
                ny = (ny + height) % height;
                neighbors += d_in[ny * width + nx];
            } else {
                // Mode Clos (Murs invisibles)
                if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                    neighbors += d_in[ny * width + nx];
                }
            }
        }
    }
    
    // ... (Le reste des règles Conway ne change pas) ...
    uint8_t cell = d_in[idx];
    uint8_t new_cell = 0;
    if (cell == 1 && (neighbors == 2 || neighbors == 3)) new_cell = 1;
    else if (cell == 0 && neighbors == 3) new_cell = 1;
    d_out[idx] = new_cell;
}

// 3. KERNEL DE DESSIN (Grid -> Pixels RGBA)
__global__ void draw_grid_kernel(uint8_t* d_grid, uchar4* d_pixels, int width, int height) {
    int x = blockIdx.x * blockDim.x + threadIdx.x;
    int y = blockIdx.y * blockDim.y + threadIdx.y;
    int idx = y * width + x;

    if (x < width && y < height) {
        uint8_t cell = d_grid[idx];
        
        // Vivant = Blanc (ou Vert Matrix), Mort = Noir
        // On pourrait mettre des dégradés ici plus tard
        if (cell == 1) {
            d_pixels[idx] = make_uchar4(0, 255, 0, 255); // Vert pur
        } else {
            d_pixels[idx] = make_uchar4(0, 0, 0, 255);   // Noir
        }
    }
}

// --- FONCTIONS HOST (Helpers) ---
// Ces fonctions calculent les dimensions de grille et lancent les kernels

void launch_init_grid(uint8_t* d_grid, int width, int height) {
    dim3 threads(16, 16);
    dim3 blocks((width + 15) / 16, (height + 15) / 16);
    init_grid_kernel<<<blocks, threads>>>(d_grid, width, height, 1234); // Seed fixe pour l'instant
}

void launch_simulation_step(uint8_t* d_in, uint8_t* d_out, int width, int height, bool isToroidal) {
    dim3 threads(16, 16);
    dim3 blocks((width + 15) / 16, (height + 15) / 16);
    game_of_life_kernel<<<blocks, threads>>>(d_in, d_out, width, height, isToroidal);
}

void launch_draw_grid(uint8_t* d_grid, uint8_t* d_pixels, int width, int height) {
    dim3 threads(16, 16);
    dim3 blocks((width + 15) / 16, (height + 15) / 16);
    // Cast uint8_t* vers uchar4* pour l'image
    draw_grid_kernel<<<blocks, threads>>>(d_grid, (uchar4*)d_pixels, width, height);
}