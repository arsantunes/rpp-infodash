// In-memory Pervasive framebuffer substitute; no hardware or credentials.
#pragma once
#include <array>
#include <cstdint>
inline constexpr int SCREEN_WIDTH = 800;
inline constexpr int SCREEN_HEIGTH = 480;
inline struct { uint16_t black = 0; } myColours;
struct TestScreen {
  std::array<bool, SCREEN_WIDTH * SCREEN_HEIGTH> blackPixels{};
  int flushes = 0;
  int invalidPoints = 0;
  void begin() {}
  void setOrientation(int) {}
  void clear() { blackPixels.fill(false); }
  void point(int x, int y, uint16_t) {
    if (x < 0 || y < 0 || x >= SCREEN_WIDTH || y >= SCREEN_HEIGTH) ++invalidPoints;
    else blackPixels[y * SCREEN_WIDTH + x] = true;
  }
  void flush() { ++flushes; }
};
inline TestScreen myScreen;
