#pragma once
#include <array>
#include "Document.hpp"

namespace painter {

// Kích thước mỗi ảnh khi xuất. Nên bằng kích thước frame thật của GD.
constexpr int EXPORT_SIZE = 128;

inline constexpr std::array<const char*, MODE_COUNT> MODE_LABELS = {
    "Cube", "Ship", "Ball", "UFO", "Wave", "Robot", "Spider", "Swing"};

// ĐOÁN, CHƯA KIỂM CHỨNG: tên sprite frame thật phải dump từ CCSpriteFrameCache trong game.
inline constexpr std::array<const char*, MODE_COUNT> FRAME_NAMES = {
    "player_01", "ship_01", "player_ball_01", "bird_01",
    "dart_01",   "robot_01", "spider_01",     "swing_01"};

inline constexpr std::array<const char*, 4> BRUSH_LABELS = {"Pixel", "Round", "Soft", "Erase"};

inline constexpr std::array<Rgba, 16> PALETTE = {{
    {255, 255, 255, 255}, {0, 0, 0, 255},       {128, 128, 128, 255}, {255, 0, 0, 255},
    {255, 128, 0, 255},   {255, 255, 0, 255},   {0, 255, 0, 255},     {0, 160, 80, 255},
    {0, 255, 255, 255},   {0, 96, 255, 255},    {0, 0, 255, 255},     {128, 0, 255, 255},
    {255, 0, 255, 255},   {255, 128, 192, 255}, {140, 80, 30, 255},   {60, 200, 160, 255},
}};

}  // namespace painter
