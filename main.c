#include "raylib.h"
#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include <math.h>

#define WINDOW_WIDTH 1024
#define WINDOW_HEIGHT 400
#define GROUND_Y 340
#define PLAYER_SIZE 40
#define PLAYER_DUCK_SIZE 25
#define ENEMY_SIZE 35

#define GRAVITY 1600.0f
#define JUMP_POWER -500.0f

typedef struct {
    Rectangle rect;
    float yVelocity;
    Texture2D texture;
    int isOnGround;
    int frameTimer;
    int isDucking;
} Player;

typedef struct {
    Rectangle rect;
    Texture2D texture;
    int active;
    float x;
    int type;
} Enemy;

Enemy enemies[30];
int enemyCount = 0;
int hi_kills;

void InitPlayer(Player* player) {
    player->rect = (Rectangle){100, GROUND_Y - PLAYER_SIZE, PLAYER_SIZE, PLAYER_SIZE};
    player->yVelocity = 0;
    player->isOnGround = 1;
    player->frameTimer = 0;
    player->isDucking = 0;
    
    Image img = LoadImage("1S.png");
    if (img.data == NULL) {
        img = GenImageColor(PLAYER_SIZE, PLAYER_SIZE, DARKGRAY);
        ImageDrawText(&img, "1C", 12, 15, 20, WHITE);
    } else {
        ImageResize(&img, PLAYER_SIZE, PLAYER_SIZE);
    }
    player->texture = LoadTextureFromImage(img);
    UnloadImage(img);
}

void InitEnemy(Enemy* enemy, float x, int type) {
    if (type == 0) {
        enemy->rect = (Rectangle){x, GROUND_Y - ENEMY_SIZE, ENEMY_SIZE, ENEMY_SIZE};
    } else {
        enemy->rect = (Rectangle){x, GROUND_Y - ENEMY_SIZE - 30, ENEMY_SIZE, ENEMY_SIZE};
    }
    enemy->active = 1;
    enemy->x = x;
    enemy->type = type;
    
    Image img = LoadImage("PYTHON.png");
    if (img.data == NULL) {
        if (type == 0) {
            img = GenImageColor(ENEMY_SIZE, ENEMY_SIZE, RED);
            ImageDrawText(&img, "Py", 8, 15, 16, WHITE);
        } else {
            img = GenImageColor(ENEMY_SIZE, ENEMY_SIZE, ORANGE);
            ImageDrawText(&img, "Py", 5, 15, 14, WHITE);
        }
    } else {
        ImageResize(&img, ENEMY_SIZE, ENEMY_SIZE);
    }
    enemy->texture = LoadTextureFromImage(img);
    UnloadImage(img);
}

void SpawnEnemy() {
    if (enemyCount < 30) {
        int type = rand() % 3;
        if (type == 2) type = 1;
        InitEnemy(&enemies[enemyCount], WINDOW_WIDTH, type);
        enemyCount++;
    }
}

void UpdatePlayer(Player* player, float dt) {
    // Приседание
    if (player->isDucking) {
        if (player->rect.height != PLAYER_DUCK_SIZE) {
            player->rect.y += PLAYER_SIZE - PLAYER_DUCK_SIZE;
            player->rect.height = PLAYER_DUCK_SIZE;
        }
    } else {
        if (player->rect.height != PLAYER_SIZE) {
            player->rect.y -= PLAYER_SIZE - PLAYER_DUCK_SIZE;
            player->rect.height = PLAYER_SIZE;
        }
    }
    
    player->yVelocity += GRAVITY * dt;
    player->rect.y += player->yVelocity * dt;
    
    if (player->rect.y + player->rect.height >= GROUND_Y) {
        player->rect.y = GROUND_Y - player->rect.height;
        player->yVelocity = 0;
        player->isOnGround = 1;
    } else {
        player->isOnGround = 0;
    }
    
    if (player->rect.y < 0) {
        player->rect.y = 0;
        if (player->yVelocity < 0) player->yVelocity = 0;
    }
    
    player->frameTimer++;
    if (player->frameTimer > 20) player->frameTimer = 0;
}

int main() {
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "1C Dino Game");
    SetTargetFPS(60);
    srand(time(NULL));
    
    Player player;
    InitPlayer(&player);
    
    int score = 0;
    int kills = 0;
    int highScore = 0;
    float gameSpeed = 300.0f;
    int gameOver = 0;
    int gameStarted = 0;
    
    float spawnTimer = 0;
    float spawnDelay = 1.8f;
    
    Rectangle ground = {0, GROUND_Y, WINDOW_WIDTH, 10};
    
    struct { float x; float y; float speed; } clouds[3];
    for (int i = 0; i < 3; i++) {
        clouds[i].x = rand() % WINDOW_WIDTH;
        clouds[i].y = 50 + rand() % 100;
        clouds[i].speed = 20 + rand() % 30;
    }
    
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (dt > 0.033f) dt = 0.033f;
        
        // Приседание
        player.isDucking = IsKeyDown(KEY_DOWN);
        
        // Прыжок (нельзя прыгать в приседе)
        if ((IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_UP)) && !player.isDucking) {
            if (!gameStarted) {
                gameStarted = 1;
            }
            if (!gameOver && player.isOnGround) {
                player.yVelocity = JUMP_POWER;
                player.isOnGround = 0;
            }
            if (gameOver) {
                gameOver = 0;
                gameStarted = 0;
                score = 0;
                kills = 0;
                gameSpeed = 300.0f;
                enemyCount = 0;
                InitPlayer(&player);
                spawnTimer = 0;
            }
        }
        
        if (gameStarted && !gameOver) {
            UpdatePlayer(&player, dt);
            
            if (gameSpeed < 650.0f) {
                gameSpeed += 8.0f * dt;
            }
            
            spawnTimer += dt;
            float currentDelay = spawnDelay;
            if (gameSpeed > 500) currentDelay = 1.2f;
            else if (gameSpeed > 400) currentDelay = 1.4f;
            
            if (spawnTimer >= currentDelay) {
                SpawnEnemy();
                spawnTimer = 0;
                spawnDelay = 1.5f + (rand() % 80) / 100.0f;
            }
            
            for (int i = 0; i < enemyCount; i++) {
                if (enemies[i].active) {
                    enemies[i].x -= gameSpeed * dt;
                    enemies[i].rect.x = enemies[i].x;
                    
                    if (enemies[i].type == 1) {
                        static float birdTime = 0;
                        birdTime += dt;
                        enemies[i].rect.y = GROUND_Y - ENEMY_SIZE - 30 + sin(birdTime * 5) * 10;
                    }
                    
                    if (enemies[i].x + ENEMY_SIZE < 0) {
                        enemies[i].active = 0;
                    }
                }
            }
            
            int newCount = 0;
            for (int i = 0; i < enemyCount; i++) {
                if (enemies[i].active) {
                    if (i != newCount) {
                        enemies[newCount] = enemies[i];
                    }
                    newCount++;
                }
            }
            enemyCount = newCount;
            
            for (int i = 0; i < enemyCount; i++) {
                if (CheckCollisionRecs(player.rect, enemies[i].rect)) {
                    if (player.yVelocity > 0 && player.rect.y + player.rect.height - enemies[i].rect.y <= 20) {
                        enemies[i].active = 0;
                        kills++;
                        score += 100;
                        player.yVelocity = -350.0f;
                    } else {
                        gameOver = 1;
                        if (score > highScore) highScore = score;
                        break;
                    }
                }
            }
            
            score++;
        }
        
        BeginDrawing();
        ClearBackground(SKYBLUE);
        
        for (int i = 0; i < 3; i++) {
            if (gameStarted) {
                clouds[i].x -= clouds[i].speed * dt;
                if (clouds[i].x + 80 < 0) clouds[i].x = WINDOW_WIDTH;
            }
            DrawCircle(clouds[i].x, clouds[i].y, 30, WHITE);
            DrawCircle(clouds[i].x + 40, clouds[i].y - 10, 25, WHITE);
            DrawCircle(clouds[i].x + 20, clouds[i].y + 15, 20, WHITE);
        }
        
        DrawRectangleRec(ground, DARKBROWN);
        
        static float lineOffset = 0;
        if (gameStarted) lineOffset += gameSpeed * dt;
        for (int i = 0; i < 30; i++) {
            float x = fmod(lineOffset + i * 50, WINDOW_WIDTH);
            DrawRectangle(x, GROUND_Y + 5, 25, 5, LIGHTGRAY);
        }
        
        for (int i = 0; i < enemyCount; i++) {
            DrawTextureEx(enemies[i].texture, (Vector2){enemies[i].rect.x, enemies[i].rect.y}, 0, 1, WHITE);
        }
        
        DrawTextureEx(player.texture, (Vector2){player.rect.x, player.rect.y}, 0, 1, WHITE);
        
        char text[100];
        sprintf(text, "%d", score / 60);
        DrawText(text, WINDOW_WIDTH - 100, 20, 36, DARKGRAY);
        
        sprintf(text, "HI %d", highScore / 60);
        DrawText(text, WINDOW_WIDTH - 100, 60, 20, DARKGRAY);
        
	sprintf(text, "KILLS: %d; HI KILLS: %d", kills, hi_kills);
        DrawText(text, 10, 20, 20, DARKGRAY);
        
        if (player.isDucking && gameStarted && !gameOver) {
            DrawText("DUCK", 10, 50, 20, DARKGRAY);
        }
        
        if (!gameStarted) {
            DrawText("PRESS SPACE TO START", 
                WINDOW_WIDTH/2 - MeasureText("PRESS SPACE TO START", 24)/2, 
                WINDOW_HEIGHT/2, 
                24, DARKGRAY);
        }
        
        if (gameOver) {
            DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, Fade(BLACK, 0.7f));
            
            DrawText("GAME OVER", 
                WINDOW_WIDTH/2 - MeasureText("GAME OVER", 40)/2, 
                WINDOW_HEIGHT/2 - 60, 
                40, RED);
            
            sprintf(text, "SCORE: %d   KILLS: %d", score / 60, kills);
            DrawText(text, 
                WINDOW_WIDTH/2 - MeasureText(text, 24)/2, 
                WINDOW_HEIGHT/2 - 10, 
                24, WHITE);
            
            DrawText("PRESS SPACE TO RESTART", 
                WINDOW_WIDTH/2 - MeasureText("PRESS SPACE TO RESTART", 20)/2, 
                WINDOW_HEIGHT/2 + 40, 
                20, LIGHTGRAY);
        }
	if (kills > hi_kills) {
		hi_kills = kills;
	}
        
        EndDrawing();
    }
    
    UnloadTexture(player.texture);
    for (int i = 0; i < enemyCount; i++) {
        UnloadTexture(enemies[i].texture);
    }
    
    CloseWindow();
    return 0;
}
