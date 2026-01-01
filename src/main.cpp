#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <imgui-SFML.h>
#include <cuda_runtime.h>
#include <vector>
#include <algorithm>
#include <iostream>

#include "gpu_wrapper.h"
#include "cpu_logic.h"

int main() {
    const int W = 1280; 
    const int H = 720;

    sf::RenderWindow window(sf::VideoMode(W, H), "Game of Life - CUDA vs CPU");
    window.setVerticalSyncEnabled(true);
    window.setFramerateLimit(60);

    if (!ImGui::SFML::Init(window)) return -1;

    // --- 1. ALLOCATION GPU (CUDA) ---
    size_t gridSize = W * H * sizeof(uint8_t);
    size_t imageSize = W * H * 4 * sizeof(uint8_t);

    uint8_t *d_grid_current, *d_grid_next, *d_pixels;
    cudaMalloc(&d_grid_current, gridSize);
    cudaMalloc(&d_grid_next, gridSize);
    cudaMalloc(&d_pixels, imageSize);

    launch_init_grid(d_grid_current, W, H);

    // --- 2. ALLOCATION CPU (RAM) ---
    std::vector<uint8_t> h_grid_current(gridSize);
    std::vector<uint8_t> h_grid_next(gridSize);
    
    cudaMemcpy(h_grid_current.data(), d_grid_current, gridSize, cudaMemcpyDeviceToHost);

    // --- 3. AFFICHAGE (Texture SFML) ---
    std::vector<uint8_t> h_pixels(imageSize);
    sf::Texture texture;
    texture.create(W, H);
    sf::Sprite sprite(texture);

    // --- 4. VARIABLES D'ÉTAT ---
    sf::Clock dtClock;         
    
    bool paused = false;
    bool isToroidal = true;
    bool useGPU = true;
    int targetGenPerSec = 30;
    float accumulator = 0.0f;
    
    int stepsCounter = 0;
    float fpsTimer = 0.0f;
    float actualSimFPS = 0.0f;
    float lastComputeTime = 0.0f;

    while (window.isOpen()) {
        sf::Time dt = dtClock.restart();
        float dtSec = dt.asSeconds();
        
        if (!paused) accumulator += dtSec;

        fpsTimer += dtSec;
        if (fpsTimer >= 0.5f) {
            actualSimFPS = (float)stepsCounter / fpsTimer;
            stepsCounter = 0;
            fpsTimer = 0.0f;
        }

        sf::Event event;
        while (window.pollEvent(event)) {
            ImGui::SFML::ProcessEvent(window, event);
            if (event.type == sf::Event::Closed) window.close();
            
            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::R) {
                    launch_init_grid(d_grid_current, W, H);
                    cudaMemcpy(h_grid_current.data(), d_grid_current, gridSize, cudaMemcpyDeviceToHost);
                }
                if (event.key.code == sf::Keyboard::Space) paused = !paused;
                
                if (event.key.code == sf::Keyboard::Add || event.key.code == sf::Keyboard::Equal) targetGenPerSec += 5;
                if (event.key.code == sf::Keyboard::Subtract || event.key.code == sf::Keyboard::Hyphen) targetGenPerSec = std::max(1, targetGenPerSec - 5);
            }
        }

        ImGui::SFML::Update(window, dt);

        // --- INTERFACE IMGUI ---
        ImGui::Begin("Contrôles", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        
        ImGui::Text("Rendu : %.0f FPS", ImGui::GetIO().Framerate);
        ImGui::Text("Calcul : %.3f ms/step", lastComputeTime);

        bool isLagging = (actualSimFPS < targetGenPerSec * 0.9f) && !paused;
        ImVec4 color = paused ? ImVec4(1,1,0,1) : (isLagging ? ImVec4(1,0,0,1) : ImVec4(0,1,0,1));
        ImGui::TextColored(color, "Vitesse : %.1f / %d Steps/s", actualSimFPS, targetGenPerSec);

        ImGui::Separator();
        
        ImGui::Text("Processeur :");
        if (ImGui::RadioButton("GPU (CUDA)", useGPU == true)) {
            if (!useGPU) {
                useGPU = true;
                cudaMemcpy(d_grid_current, h_grid_current.data(), gridSize, cudaMemcpyHostToDevice);
            }
        }
        ImGui::SameLine();
        if (ImGui::RadioButton("CPU (C++)", useGPU == false)) {
            if (useGPU) {
                useGPU = false;
                cudaMemcpy(h_grid_current.data(), d_grid_current, gridSize, cudaMemcpyDeviceToHost);
            }
        }

        ImGui::Separator();

        if (ImGui::Button("-", ImVec2(30, 0))) targetGenPerSec = std::max(1, targetGenPerSec - 5);
        ImGui::SameLine();
        ImGui::PushItemWidth(50);
        ImGui::DragInt("##target", &targetGenPerSec, 1, 1, 500, "%d");
        ImGui::PopItemWidth();
        ImGui::SameLine();
        if (ImGui::Button("+", ImVec2(30, 0))) targetGenPerSec += 5;

        ImGui::Checkbox("Torique", &isToroidal);
        
        if (ImGui::Button(paused ? "LECTURE" : "PAUSE", ImVec2(-1, 0))) paused = !paused;
        if (ImGui::Button("RESET", ImVec2(-1, 0))) {
            launch_init_grid(d_grid_current, W, H);
            cudaMemcpy(h_grid_current.data(), d_grid_current, gridSize, cudaMemcpyDeviceToHost);
        }

        ImGui::End();

        // --- SIMULATION ---
        float updateInterval = 1.0f / (float)targetGenPerSec;
        
        if (accumulator >= updateInterval) {
            sf::Clock timer;
            int loops = 0;

            while (accumulator >= updateInterval && loops < 10) {
                
                if (useGPU) {
                    // --- VERSION GPU ---
                    launch_simulation_step(d_grid_current, d_grid_next, W, H, isToroidal);
                    std::swap(d_grid_current, d_grid_next);
                } else {
                    // --- VERSION CPU ---
                    cpu_simulation_step(h_grid_current, h_grid_next, W, H, isToroidal);
                    std::swap(h_grid_current, h_grid_next);
                }

                accumulator -= updateInterval;
                stepsCounter++;
                loops++;
            }

            if (useGPU) cudaDeviceSynchronize();
            
            lastComputeTime = timer.getElapsedTime().asMicroseconds() / 1000.0f;
        }

        // --- RENDU (DESSIN) ---
        if (useGPU) {
            launch_draw_grid(d_grid_current, d_pixels, W, H);
            cudaMemcpy(h_pixels.data(), d_pixels, imageSize, cudaMemcpyDeviceToHost);
        } else {
            for (int i = 0; i < W * H; ++i) {
                uint8_t cell = h_grid_current[i];
                int idx = i * 4;
                if (cell) {
                    h_pixels[idx] = 0; h_pixels[idx+1] = 255; h_pixels[idx+2] = 0; h_pixels[idx+3] = 255; // Vert
                } else {
                    h_pixels[idx] = 0; h_pixels[idx+1] = 0; h_pixels[idx+2] = 0; h_pixels[idx+3] = 255;   // Noir
                }
            }
        }

        texture.update(h_pixels.data());

        window.clear();
        window.draw(sprite);
        ImGui::SFML::Render(window);
        window.display();
    }

    ImGui::SFML::Shutdown();
    cudaFree(d_grid_current);
    cudaFree(d_grid_next);
    cudaFree(d_pixels);
    return 0;
}