#pragma once
#include <cstdint>
#include <random>

#include "Wall.h"

class Maze {
public:
  static constexpr int COLS = 8;
  static constexpr int ROWS = 4;
  static constexpr int CELL_SIZE = 30;
  static constexpr int WALL_THICKNESS = 4;
  static constexpr int PLAYER_SIZE = 16;
  static constexpr int GOAL_SIZE = 16;
  static constexpr int MAX_WALLS = ROWS * (COLS + 1) + (ROWS + 1) * COLS;

  Wall walls[MAX_WALLS];
  int wallCount = 0;
  int pathLength = 0;
  int targetPathLength = 0;
  int16_t startX = 0;
  int16_t startY = 0;
  int16_t goalX = 0;
  int16_t goalY = 0;

  void generate(int level, uint32_t seed, int16_t originY);

private:
  void buildCandidate(std::mt19937 &rng,
                      uint8_t v[ROWS][COLS + 1],
                      uint8_t h[ROWS + 1][COLS]) const;
  int shortestPath(const uint8_t v[ROWS][COLS + 1],
                   const uint8_t h[ROWS + 1][COLS]) const;
};
