#include "Maze.h"

#include <algorithm>
#include <cstring>

void Maze::buildCandidate(std::mt19937 &rng,
                          uint8_t v[ROWS][COLS + 1],
                          uint8_t h[ROWS + 1][COLS]) const {
  memset(v, 1, ROWS * (COLS + 1));
  memset(h, 1, (ROWS + 1) * COLS);

  bool visited[ROWS][COLS] = {};
  int stack[ROWS * COLS];
  int sp = 0;

  visited[0][0] = true;
  stack[sp++] = 0;

  while (sp > 0) {
    int current = stack[sp - 1];
    int r = current / COLS;
    int c = current % COLS;

    int dirs[4] = {0, 1, 2, 3};  // up, down, left, right
    for (int i = 3; i > 0; --i) {
      int j = static_cast<int>(rng() % (i + 1));
      std::swap(dirs[i], dirs[j]);
    }

    bool moved = false;
    for (int k = 0; k < 4; ++k) {
      int nr = r;
      int nc = c;
      switch (dirs[k]) {
        case 0: --nr; break;
        case 1: ++nr; break;
        case 2: --nc; break;
        case 3: ++nc; break;
      }

      if (nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS || visited[nr][nc]) {
        continue;
      }

      if (dirs[k] == 0) {
        h[r][c] = 0;
      } else if (dirs[k] == 1) {
        h[r + 1][c] = 0;
      } else if (dirs[k] == 2) {
        v[r][c] = 0;
      } else {
        v[r][c + 1] = 0;
      }

      visited[nr][nc] = true;
      stack[sp++] = nr * COLS + nc;
      moved = true;
      break;
    }

    if (!moved) {
      --sp;
    }
  }
}

int Maze::shortestPath(const uint8_t v[ROWS][COLS + 1],
                       const uint8_t h[ROWS + 1][COLS]) const {
  int dist[ROWS][COLS];
  memset(dist, -1, sizeof(dist));

  int queue[ROWS * COLS];
  int head = 0;
  int tail = 0;

  dist[0][0] = 0;
  queue[tail++] = 0;

  const int goalR = ROWS - 1;
  const int goalC = COLS - 1;

  while (head < tail) {
    int current = queue[head++];
    int r = current / COLS;
    int c = current % COLS;
    int d = dist[r][c];

    if (r == goalR && c == goalC) {
      return d;
    }

    if (r > 0 && !h[r][c] && dist[r - 1][c] < 0) {
      dist[r - 1][c] = d + 1;
      queue[tail++] = (r - 1) * COLS + c;
    }
    if (r < ROWS - 1 && !h[r + 1][c] && dist[r + 1][c] < 0) {
      dist[r + 1][c] = d + 1;
      queue[tail++] = (r + 1) * COLS + c;
    }
    if (c > 0 && !v[r][c] && dist[r][c - 1] < 0) {
      dist[r][c - 1] = d + 1;
      queue[tail++] = r * COLS + (c - 1);
    }
    if (c < COLS - 1 && !v[r][c + 1] && dist[r][c + 1] < 0) {
      dist[r][c + 1] = d + 1;
      queue[tail++] = r * COLS + (c + 1);
    }
  }

  return 0;
}

void Maze::generate(int level, uint32_t seed, int16_t originY) {
  if (level < 1) {
    level = 1;
  }

  int target = 10 + 2 * (level - 1);
  if (target > 28) {
    target = 28;
  }

  std::mt19937 rng(seed);
  uint8_t bestV[ROWS][COLS + 1];
  uint8_t bestH[ROWS + 1][COLS];
  memset(bestV, 1, sizeof(bestV));
  memset(bestH, 1, sizeof(bestH));

  int bestPath = 0;
  int bestDiff = 0x7fffffff;

  for (int i = 0; i < 64; ++i) {
    uint8_t v[ROWS][COLS + 1];
    uint8_t h[ROWS + 1][COLS];
    buildCandidate(rng, v, h);

    int path = shortestPath(v, h);
    int diff = (path > target) ? (path - target) : (target - path);

    if (diff < bestDiff) {
      bestDiff = diff;
      bestPath = path;
      memcpy(bestV, v, sizeof(bestV));
      memcpy(bestH, h, sizeof(bestH));
    }
    if (diff == 0) {
      break;
    }
  }

  wallCount = 0;

  for (int r = 0; r < ROWS; ++r) {
    for (int c = 0; c <= COLS; ++c) {
      if (!bestV[r][c]) {
        continue;
      }
      Wall wall;
      wall.x = static_cast<int16_t>(c * CELL_SIZE - WALL_THICKNESS / 2);
      wall.y = static_cast<int16_t>(originY + r * CELL_SIZE - WALL_THICKNESS / 2);
      wall.w = WALL_THICKNESS;
      wall.h = CELL_SIZE + WALL_THICKNESS;
      walls[wallCount++] = wall;
    }
  }

  for (int r = 0; r <= ROWS; ++r) {
    for (int c = 0; c < COLS; ++c) {
      if (!bestH[r][c]) {
        continue;
      }
      Wall wall;
      wall.x = static_cast<int16_t>(c * CELL_SIZE - WALL_THICKNESS / 2);
      wall.y = static_cast<int16_t>(originY + r * CELL_SIZE - WALL_THICKNESS / 2);
      wall.w = CELL_SIZE + WALL_THICKNESS;
      wall.h = WALL_THICKNESS;
      walls[wallCount++] = wall;
    }
  }

  const int playerOffset = (CELL_SIZE - PLAYER_SIZE) / 2;
  const int goalOffset = (CELL_SIZE - GOAL_SIZE) / 2;

  startX = static_cast<int16_t>(playerOffset);
  startY = static_cast<int16_t>(originY + playerOffset);
  goalX = static_cast<int16_t>((COLS - 1) * CELL_SIZE + goalOffset);
  goalY = static_cast<int16_t>(originY + (ROWS - 1) * CELL_SIZE + goalOffset);

  pathLength = bestPath;
  targetPathLength = target;
}
