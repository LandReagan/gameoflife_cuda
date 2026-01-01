#pragma once
#include <cstdint>

// Initialise la grille avec du bruit aléatoire (0 ou 1)
void launch_init_grid(uint8_t* d_grid, int width, int height);

// Calcule une étape : lit 'd_in', écrit 'd_out'
void launch_simulation_step(uint8_t* d_in, uint8_t* d_out, int width, int height, bool isToroidal);

// Dessine la grille 'd_grid' dans les 'd_pixels' pour l'affichage
void launch_draw_grid(uint8_t* d_grid, uint8_t* d_pixels, int width, int height);