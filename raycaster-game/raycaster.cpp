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

// ------------- state -----------------
uint32_t framebuffer[SCREEN_W * SCREEN_H];
uint32_t textures[NUM_TEX][TEX_SIZE * TEX_SIZE];

double posX = 5.5, posY = 2.5;   // player position (title units)
double dirX = -1.0, dirY = 0.0;  // facing direction
double planeX = 0.0, planeY = 0.66;  // camera plane (sets -66 degree FOV)

bool showMinimap = true; 

// -------- helpers ----------------
uint32_t hash2(int x, int y)
{
    uint32_t h = static_cast<uint32_t>(x) * 374761393 + static_cast<uint32_t>(y) * 668265263;
    h = (h ^ (h >> 13)) * 1274126177;
    return h ^ (h >> 16);

}

inline uint32_t rgb(int r, int g, int b)
{
   r = std::clamp(r, 0, 255);
   g = std::clamp(g, 0, 255);
   b = std::clamp(b, 0, 255);
   return (static_cast<uint32_t>(r) << 16) | (static_cast<uint32_t>(g) << 8) | static_cast<uint32_t>(b);

}

inline uint32_t shade(uint32_t c, double k)
{
    if (k > 1.0) k = 1.0;
    if (k < 0.0) k = 0.0;
    int r = static_cast<int>(((c >> 16) & 255) * k);
    int g = static_cast<int>(((c >> 8) & 255) * k);
    int b = static_cast<int>(((c & 255) * k));
    return rgb ( r, g, b);
}

inline void putPixel(int x, int y, uint32_t  c)
{
    if (x < 0 || y < 0 || x >= SCREEN_W || y >= SCREEN_H) return; 
    framebuffer[y * SCREEN_W + x] = c;
}

bool isWall(double x, double y)
{
    int mx = static_cast<int>(std::floor(x));
    int my = static_cast<int>(std::floor(y));
    if (mx < 0 || my < 0 || mx >= MAP_W || my >= MAP_H) return true;
    return worldMap[my][mx] != 0;
}

// ------------ textures in code -------------
void buildTextures()
{
    for (int y = 0; y < TEX_SIZE; y++) 
    {
        for (int x = 0; x < TEX_SIZE; x++)
        {
            // 0; brick
            int rowOffset = ((y / 16) % 2) * 16;
            bool mortar = (y % 16 == 0) || (((x + rowOffset) % 32 == 0));
            textures [0][y * TEX_SIZE + x ] = mortar
            ? rgb(60 + noise / 2, 58 + noise / 2, 55 + noise / 2)
            : rgb(125 + noise, 52 + noise / 2, 40 + noise / 3);

            // 1: rough stone
            int s = 70 + static_cast<int>(hash2(x / 2, y / 2) % 50);
            textures[1][y * TEX_SIZE + x] = rgb(s, s, s + 6);

            // wood plamks 
            bool gap = (x % 16 == 0);
            int g = static_cast<int>(hash2(x, y / 8) % 20);
            textures[2][y * TEX_SIZE + x] = gap ? rgb(25, 15, 8) : rgb(95 + g, 62 + g, 32 + g / 2);
        }  
    }
}

// ----------- rendering -----------------
void renderMinimap()
{
    const int s = 4, ox = 4, oy = 4;

    for (int my = 0; my < MAP_H; my++)
        for (int mx = 0; mx < MAP_W; mx++)
        {
            uint32_t c = worldMap[my][mx] ? rgb(150, 150, 150) : rgb(20, 20, 20);
            for (int py = 0; py < s - 1; py++)
                for (int px = 0; px < s - 1; px++)
                    putPixel(ox + mx * s + px, oy + my * s + py, c);
        }
    int px = ox + static_cast<int>(posX * s);
    int py = oy + static_cast<int>(posY * s);
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++)
            putPixel(px + dx, py + dy, rgb(255, 40, 40));
    
    putPixel(px + static_cast<int>(dirX * 4), py + static_cast<int>(dirY * 4), rgb(255, 255, 0));        
}

void render(double t)
{
    // flashlight flicker style 
    double flicker = 0.92 + 0.08 * std::sin(t * 37.0) * std::sin(t * 11.0);
    if (hash(static_cast<int>(t * 9.0), 7) % 29 == 0) flicker *= 0.35
}