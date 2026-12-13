#ifndef GAMECONSTANTS_H
#define GAMECONSTANTS_H

namespace Config {
    constexpr int TILE_SIZE = 28;
    constexpr int ROWS = 21;
    constexpr int COLS = 19;
    constexpr int FPS_MS = 16;
    constexpr int POWER_DURATION_MS = 7000;
    constexpr int START_DELAY_MS = 1200;
    constexpr int STARTING_LIVES = 3;
    constexpr int PLAYER_SPEED = 2;
    constexpr int ENEMY_SPEED = 2;
}

enum class Direction {
    None,
    Up,
    Down,
    Left,
    Right
};

#endif // GAMECONSTANTS_H
