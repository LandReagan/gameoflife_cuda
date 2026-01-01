cmake_minimum_required(VERSION 3.18)

project(GameOfLife_CUDA LANGUAGES CXX CUDA)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- 1. Config ---
# The following line is for an RTX3070 (Ampere):
set(CMAKE_CUDA_ARCHITECTURES 86)

# General case
if(NOT DEFINED CMAKE_CUDA_ARCHITECTURES)
    set(CMAKE_CUDA_ARCHITECTURES native)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CUDA_STANDARD 17)

include(FetchContent)

# --- 2. SFML (Base graphique) ---
FetchContent_Declare(
  SFML
  GIT_REPOSITORY https://github.com/SFML/SFML.git
  GIT_TAG        2.6.1
)
# On désactive l'audio et le réseau pour aller plus vite
set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(SFML)

# --- 3. Dear ImGui (La librairie UI pure) ---
FetchContent_Declare(
  imgui
  GIT_REPOSITORY https://github.com/ocornut/imgui.git
  GIT_TAG        v1.90
)
FetchContent_MakeAvailable(imgui)

# --- 4. ImGui-SFML (Le pont) ---
# On lui dit où on a téléchargé ImGui juste au-dessus
set(IMGUI_DIR ${imgui_SOURCE_DIR})
# On lui dit d'utiliser notre version de SFML téléchargée (pas celle du système)
set(IMGUI_SFML_FIND_SFML OFF)

FetchContent_Declare(
  imgui-sfml
  GIT_REPOSITORY https://github.com/SFML/imgui-sfml.git
  GIT_TAG        v2.6
)
FetchContent_MakeAvailable(imgui-sfml)

# --- 5. CUDA ---
find_package(CUDAToolkit REQUIRED)

# --- 6. Exécutable ---
file(GLOB_RECURSE SOURCES "src/*.cpp" "src/*.cu")

add_executable(GameOfLife ${SOURCES})

# --- 7. Linkage ---
target_link_libraries(GameOfLife PRIVATE 
    sfml-graphics 
    sfml-window 
    sfml-system
    ImGui-SFML::ImGui-SFML
    CUDA::cudart
)