// raycaster.cpp - retro software raycaster (Win32 + GDI, no external libraries)
// 
// build (MinGw g++): g++ raycaster.cpp -o raycaster.exe -02 -lgdi32 
// build (MSVC):      cl /02 /EHsc raycaster.cpp user32.lib gdi32.lib
// 
// controls: W/S move, A/D strafe, Left/Right turn, Shift sprint, M minimap, Esc exit

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace {
    // -------------------- settings ----------------------
    constexpr int SCREEN_W     = 320;   // internal resolution
    constexpr int SCREEN_H     = 200;
    constexpr int WiNDOW_SCALE = 3;     // window = 960 x 600
    constexpr int TEX_SIZE     = 64; 
    constexpr int NUM_TEX      = 3; 
    constexpr int pi           = 3.14159265358979323846;

    constexpr double MOVE_SPEED = 2.6;   // tiles per second
    constexpr double SPRINT_MULT = 1.5; 
    constexpr double TURN_SPEED = 2.2; 
    constexpr double PLAYER_RADIUS = 0.2;
    constexpr double FOG_DENSITY = 0.14; 

    constexpr uint32_t CEILING_COLOR = 0x1c1c24;
    constexpr uint32_t FLOOR_COLOR = 0x2a2520;

    // ----------- world ------------

    constexpr int MAP_W = 16; 
    constexpr int MAP_H = 16; 

    // 0 = empty, 1 = brick, 2 = stone, 3 = wood
constexpr int worldMap[MAP_H][MAP_W] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1},
    {1,0,2,2,0,0,0,1,0,0,3,3,0,0,0,1},
    {1,0,2,0,0,0,0,0,0,0,0,3,0,0,0,1},
    {1,0,0,0,0,1,1,1,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,2,0,0,1},
    {1,1,1,0,1,1,1,1,1,1,0,1,2,0,0,1},
    {1,0,0,0,0,0,0,0,0,1,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,1,0,0,0,0,0,1},
    {1,0,3,3,0,0,2,0,0,0,0,0,1,1,0,1},
    {1,0,0,0,0,0,2,0,0,1,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,1,1,1,0,1,1,1},
    {1,1,1,1,0,1,1,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,1,0,0,2,2,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
};



}