#pragma once
#include <stdbool.h>

typedef struct {
    float player_y;
    float ai_y;
    float ball_x, ball_y;
    float ball_vx, ball_vy;
    int player_score;
    int ai_score;
    int width;
    int height;
} GameState;

void core_init(GameState* state, int width, int height);
void core_handle_input(GameState* state, const bool keys[256], float dt);
void core_update(GameState* state, float dt);