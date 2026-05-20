#include "core.h"
#include <windows.h>
#include <math.h>
#include <stdlib.h>

#define PADDLE_W  15.0f
#define PADDLE_H  80.0f
#define BALL_R    8.0f
#define P_SPEED   350.0f
#define B_SPEED   250.0f
#define AI_SPEED  200.0f

static float clamp(float v, float min, float max) {
    return (v < min) ? min : ((v > max) ? max : v);
}

void core_init(GameState* state, int width, int height) {
    state->width = width;
    state->height = height;
    state->player_score = 0;
    state->ai_score = 0;
    state->player_y = (float)height / 2.0f - PADDLE_H / 2.0f;
    state->ai_y = (float)height / 2.0f - PADDLE_H / 2.0f;
    state->ball_x = (float)width / 2.0f;
    state->ball_y = (float)height / 2.0f;

    float angle = (rand() % 41 - 20) * 0.0174533f;
    int dir = (rand() % 2 == 0) ? 1 : -1;
    state->ball_vx = dir * cosf(angle) * B_SPEED;
    state->ball_vy = sinf(angle) * B_SPEED;
}

void core_handle_input(GameState* state, const bool keys[256], float dt) {
    float move = 0.0f;
    if (keys[VK_UP])   move -= P_SPEED;
    if (keys[VK_DOWN]) move += P_SPEED;
    state->player_y = clamp(state->player_y + move * dt, 0.0f, (float)state->height - PADDLE_H);
}

void core_update(GameState* state, float dt) {
    // ИИ: реагирует только на летящий вправо мяч 
    if (state->ball_vx > 0) {
        float ai_center = state->ai_y + PADDLE_H / 2.0f;
        float diff = state->ball_y - ai_center;
        if (diff > 20.0f)      state->ai_y += AI_SPEED * dt;
        else if (diff < -20.0f) state->ai_y -= AI_SPEED * dt;
    }
    state->ai_y = clamp(state->ai_y, 0.0f, (float)state->height - PADDLE_H);

    // движение мяча 
    state->ball_x += state->ball_vx * dt;
    state->ball_y += state->ball_vy * dt;

    // отскок от верха/низа 
    if (state->ball_y - BALL_R <= 0.0f) {
        state->ball_y = BALL_R;
        state->ball_vy = -state->ball_vy;
    }
    else if (state->ball_y + BALL_R >= (float)state->height) {
        state->ball_y = (float)state->height - BALL_R;
        state->ball_vy = -state->ball_vy;
    }

    // левая ракетка (игрок) 
    float p1_left = 30.0f;
    float p1_right = p1_left + PADDLE_W;
    if (state->ball_vx < 0 &&
        state->ball_x + BALL_R >= p1_left &&
        state->ball_x - BALL_R <= p1_right &&
        state->ball_y + BALL_R >= state->player_y &&
        state->ball_y - BALL_R <= state->player_y + PADDLE_H) {
        state->ball_x = p1_right + BALL_R; // коррекция позиции
        state->ball_vx = fabsf(state->ball_vx) * 1.05f;
        float hit = (state->ball_y - (state->player_y + PADDLE_H / 2.0f)) / (PADDLE_H / 2.0f);
        state->ball_vy = clamp(hit * B_SPEED * 0.8f, -B_SPEED, B_SPEED);
    }

    // правая ракетка (ИИ) 
    float p2_left = (float)state->width - 30.0f - PADDLE_W;
    float p2_right = p2_left + PADDLE_W;
    if (state->ball_vx > 0 &&
        state->ball_x + BALL_R >= p2_left &&
        state->ball_x - BALL_R <= p2_right &&
        state->ball_y + BALL_R >= state->ai_y &&
        state->ball_y - BALL_R <= state->ai_y + PADDLE_H) {
        state->ball_x = p2_left - BALL_R; // коррекция позиции
        state->ball_vx = -fabsf(state->ball_vx) * 1.05f;
        float hit = (state->ball_y - (state->ai_y + PADDLE_H / 2.0f)) / (PADDLE_H / 2.0f);
        state->ball_vy = clamp(hit * B_SPEED * 0.8f, -B_SPEED, B_SPEED);
    }

    // гол 
    if (state->ball_x < 0.0f) {
        state->ai_score++;
        state->ball_x = (float)state->width / 2.0f;
        state->ball_y = (float)state->height / 2.0f;
        state->ball_vx = B_SPEED;
        state->ball_vy = 0.0f;
    }
    else if (state->ball_x > (float)state->width) {
        state->player_score++;
        state->ball_x = (float)state->width / 2.0f;
        state->ball_y = (float)state->height / 2.0f;
        state->ball_vx = -B_SPEED;
        state->ball_vy = 0.0f;
    }
}