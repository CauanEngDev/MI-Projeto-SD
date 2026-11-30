#ifndef _BASIS_H_
#define _BASIS_H_

#include <stdbool.h>
#include <stdlib.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "config.h"

#define FREE_CELL 0
#define ENEMY 9

// <COMMON_STRUCTS>
typedef struct Player Player;
struct Player{
    Vector2 position;
    float angleY;
    void (*HandleMovement)(Player*);
    void (*HandleRotation)(Player*);
    void (*UpdateShooting)(Player*);
};

typedef struct {
    Vector2 position;
    bool active;
} Enemy;

typedef struct {
    double dirX;
    double dirY;
    int mapX;
    int mapY;
    double sideDistX;
    double sideDistY;
    double deltaDistX;
    double deltaDistY;
    int stepX;
    int stepY;
    int side;
    bool isCenterRay;
    double perpWallDist;
    int lineHeight;
    int drawStart;
    int drawEnd;
    Color color;
} RayData;
// </COMMON_STRUCTS>

//<GLOBALS>
static Enemy enemies[MAX_ENEMIES];
static int enemiesKilled = 0;
static int hittedEnemy = -1;
double FOV_RATIO = ((CAMERA_FOV * PI / 180.0) / 2.0);

int worldMap[mapWidth][mapHeight]=
{
  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,2,2,2,2,2,0,0,0,0,3,0,3,0,3,0,0,0,1},
  {1,0,0,0,0,0,2,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,2,0,0,0,2,0,0,0,0,3,0,0,0,3,0,0,0,1},
  {1,0,0,0,0,0,2,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,2,2,0,2,2,0,0,0,0,3,0,3,0,3,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,4,4,4,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,0,4,0,0,0,0,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,0,0,0,0,5,0,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,0,4,0,0,0,0,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,0,4,4,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,4,4,4,4,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
  };
/*
  int worldMap[mapWidth][mapHeight]=
{
  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};
*/

void HandleMovement(Player* player);
void HandleRotation(Player* player);
void UpdateShooting(Player* player);

//</GLOBALS>

// <FUNCTIONS>

// Quake implementation
float Q_rsqrt(float number) {
    uint32_t bits;
    float x2 = number * 0.5F;
    float y = number;
    const float threehalfs = 1.5F;

    /* memcpy evita aliasing estrito e funciona tanto em ARM32 quanto em host64. */
    memcpy(&bits, &y, sizeof bits);
    bits = 0x5f3759dfu - (bits >> 1);
    memcpy(&y, &bits, sizeof y);
    y = y * (threehalfs - (x2 * y * y));
    return y;
}

// TODO CHANGES
// INITIALIZE ENEMIES IN ARRAY
void InitEnemies() {
    for (int i = 0; i < MAX_ENEMIES; i++)
        enemies[i].active = false;
}

// TODO CHANGES
// SPAWN ENEMYS AT RANDOM POSITION IF RANDOM POSITION IS A SET DISTANCE OF PLAYER
void SpawnEnemy(Player* player) {
    if (rand()%1000 <= ENEMY_SPAWN_RATE) return;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) {
            int attempts = 0;
            bool valid = false;
            int mapX, mapY;

            while (attempts < 100 && !valid) {
                mapX = rand() % mapWidth;
                mapY = rand() % mapHeight;

                float dx = (float)mapX + 0.5f - player->position.x;
                float dz = (float)mapY + 0.5f - player->position.y;
                float inv_distance = Q_rsqrt(dx * dx + dz * dz);

                valid = (inv_distance < 1.0f/MIN_SPAWN_DISTANCE) && // far enough from player
                        (worldMap[mapX][mapY] == FREE_CELL);

                attempts++;
            }

            if (valid) {
                enemies[i].position.x = mapX;
                enemies[i].position.y = mapY;
                enemies[i].active = true;
                worldMap[mapX][mapY] = ENEMY;
            }
            break;
        }
    }
}

// change enemy position
bool UpdateEnemy(Player* player, Enemy* enemy) { 
    float ex = enemy->position.x;
    float ey = enemy->position.y;

    // direction and inv of dist
    float dx = player->position.x - ex;
    float dy = player->position.y - ey;
    float inv_distance = Q_rsqrt(dx*dx + dy*dy);

    // colision with player
    if (inv_distance >= 1.0f/COLLISION_DIST)
        return true;


    // find normalized vector
    dx *= inv_distance;
    dy *= inv_distance;
    
    float newX = ex + dx * ENEMY_SPEED;
    float newY = ey + dy * ENEMY_SPEED;

    // verify colisions with walls
    int mapX = (int)round(newX);
    int mapY = (int)round(newY);
    
    if (mapX >= 0 && mapX < mapWidth && 
        mapY >= 0 && mapY < mapHeight) {
            if (worldMap[mapX][mapY] == FREE_CELL) {
                enemy->position.x = newX;
                enemy->position.y = newY;
        }
    }


    // update map
    worldMap[(int)round(enemy->position.x)][(int)round(enemy->position.y)] = ENEMY;
    return false;
}

// MOVE ENEMIES TOWARDS PLAYER AND CHECK IF IT COLLIDES WITH PLAYER, IF COLLIDES RETURN TRUE TO CLOSE GAME
bool UpdateEnemies(Player* player) {
    bool gameOver = false;

    // clean old positions
    for (int i = 0; i < MAX_ENEMIES; i++)
        if (enemies[i].active)
            worldMap[(int)round(enemies[i].position.x)][(int)round(enemies[i].position.y)] = FREE_CELL;

    // update each enemy
    for (int i = 0; i < MAX_ENEMIES; i++)
        if(enemies[i].active && (gameOver = UpdateEnemy(player, &enemies[i]))) break;

    return gameOver;
}

// Change internal reference to killed enemy
void UpdateEnemyHitted(Enemy* enemy) {
    enemy->active = false;
    worldMap[(int) round(enemy->position.x)][(int) round(enemy->position.y)] = FREE_CELL;
    enemiesKilled++;
}

// CHECK IF PLAYER HIT AN ENEMY
void CheckBulletHit(Player *player) {
    (void)player;
    if (hittedEnemy == - 1) return;
    UpdateEnemyHitted(&enemies[hittedEnemy]);
    hittedEnemy = -1;

}

// TODO CHANGES
// INITIALIZE PLAYER POSITION AND CAMERA
void InitPlayer(Player *p) {
    p->position = (Vector2){ 22.0f, 12.0f };
    p->angleY = PI;

    p->HandleMovement = HandleMovement;
    p->HandleRotation = HandleRotation;
    p->UpdateShooting = UpdateShooting;
    
    // check collision
    if (worldMap[(int)p->position.x][(int)p->position.y] != FREE_CELL) {
        fprintf(stderr, "Doom: jogador inicializado dentro de uma parede.\n");
        exit(EXIT_FAILURE);
    }
}

// CHECK IF A KEY OF MOVEMENT IS PRESSED
void HandleMovementInput(Player *player, Vector2 *dir) {
    (void)player;
    dir->x = (IsKeyDown(KEY_W) - IsKeyDown(KEY_S)) * MOVE_SPEED;
    dir->y = (IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) * MOVE_SPEED;
}

// HANDLE MOVEMENT INPUT AND CHANGE PLAYER POSITION
void HandleMovement(Player *player) {
    Vector2 dir = {0};
    HandleMovementInput(player, &dir);
    
    // Calculate dx and dy
    float moveX = dir.x * cos(player->angleY) - dir.y * sin(player->angleY);
    float moveY = dir.x * sin(player->angleY) + dir.y * cos(player->angleY);
    
    // new pos
    float newX = player->position.x + moveX;
    float newY = player->position.y + moveY;
    
    // check if is free
    if (worldMap[(int)newX][(int)player->position.y] == FREE_CELL)
        player->position.x = newX;
    if (worldMap[(int)player->position.x][(int)newY] == FREE_CELL)
        player->position.y = newY;
}
// TODO CHANGES
// HANDLE PLAYER MOUSE ROTATION AND NORMALIZE ANGLE
void HandleRotation(Player *player) {
    Vector2 mouseDelta = GetMouseDelta();
    player->angleY -= mouseDelta.x * 0.003f;
}

// CHECK IF SHOULD CLOSE GAME, IF PLAYER PRESSED ESC OR THERE WAS A CLOSE BOOL SIGNAL
bool ShouldClose(bool close) {
    return close ? true : WindowShouldClose();
}

// CHECK IF PLAYER CAN SHOOT AGAIN AND CHECK IF PLAYER WANTS TO SHOOT
void UpdateShooting(Player *player) {
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        CheckBulletHit(player);
}

// CALCULATE HOW MANY ENEMYS ARE ALIVE
int GetActiveEnemyCount() {
    int count = 0;
    for (int i = 0; i < MAX_ENEMIES; i++)
        if (enemies[i].active) count++;
    return count;
}

// DRAW HORIZONTAL/VERTICAL LINE AS ONE FILLED RECTANGLE
/* O raycaster so precisa de linhas horizontais (mira) e verticais (colunas).
 * Cada linha vira um unico retangulo preenchido no coprocessador, nunca uma
 * sequencia de chamadas de desenho por pixel no ARM.
 */
void MyDrawLine(int x0, int y0, int x1, int y1, Color color) {
    if (x0 != x1 && y0 != y1)
        return; /* este backend nao rasteriza linhas diagonais */

    if (x0 > x1) { int temp = x0; x0 = x1; x1 = temp; }
    if (y0 > y1) { int temp = y0; y0 = y1; y1 = temp; }

    DrawRectangle(x0, y0, x1 - x0 + 1, y1 - y0 + 1, color);
}

void DrawCrosshair() {
    MyDrawLine(screenWidth/2 - CROSSHAIR_SIZE, screenHeight/2,
        screenWidth/2 + CROSSHAIR_SIZE, screenHeight/2, CROSSHAIR_COLOR);

    MyDrawLine(screenWidth/2, screenHeight/2 - CROSSHAIR_SIZE,
            screenWidth/2, screenHeight/2 + CROSSHAIR_SIZE, CROSSHAIR_COLOR);
}

// calculate the direction of the ray
void CalculateRayDirection(Player *player, int x, double *rayDirX, double *rayDirY) {
    double angleCos = cos(player->angleY);
    double angleSin = sin(player->angleY);
    
    // direction vector
    double dirX = angleCos;
    double dirY = angleSin;
    
    // camera plane
    double planeX = -angleSin * FOV_RATIO;
    double planeY = angleCos * FOV_RATIO;
    
    // radius position in camera space
    double cameraX = 2 * x / (double)screenWidth - 1;
    *rayDirX = dirX + planeX * cameraX;
    *rayDirY = dirY + planeY * cameraX;
}

// innit ray data
void InitializeRayData(Player *player, RayData *ray, double rayDirX, double rayDirY) {
    float posX = player->position.x;
    float posY = player->position.y;

    // player grid position
    ray->mapX = (int)posX;
    ray->mapY = (int)posY;
    
    // lenght between sides of grid
    ray->deltaDistX = (rayDirX == 0) ? MYDBL_MAX : fabs(1 / rayDirX);
    ray->deltaDistY = (rayDirY == 0) ? MYDBL_MAX : fabs(1 / rayDirY);

    // step direction & min dist
    if (rayDirX < 0) {
        ray->stepX = -1;
        ray->sideDistX = (posX - ray->mapX) * ray->deltaDistX;
    } else {
        ray->stepX = 1;
        ray->sideDistX = (ray->mapX + 1.0 - posX) * ray->deltaDistX;
    }
    
    if (rayDirY < 0) {
        ray->stepY = -1;
        ray->sideDistY = (posY - ray->mapY) * ray->deltaDistY;
    } else {
        ray->stepY = 1;
        ray->sideDistY = (ray->mapY + 1.0 - posY) * ray->deltaDistY;
    }
}

// DDA algorithm for colision detetion
void PerformDDA(RayData *ray) {
    // Pré-cálculo de limites
    const int mapW = mapWidth - 1;
    const int mapH = mapHeight - 1;
    
    // Globals pointers in local scope
    int *mapX = &ray->mapX;
    int *mapY = &ray->mapY;
    double *sideDistX = &ray->sideDistX;  
    double *sideDistY = &ray->sideDistY;  
    const double deltaX = ray->deltaDistX;
    const double deltaY = ray->deltaDistY;
    const int stepX = ray->stepX;
    const int stepY = ray->stepY;
    
    while (1) {
        // first X step
        if (*sideDistX < *sideDistY) {
            *sideDistX += deltaX;
            *mapX += stepX;
            ray->side = 0;
            
            // check x limits
            if ((unsigned)*mapX > (unsigned)mapW) break;
        } 
        else {
            *sideDistY += deltaY;
            *mapY += stepY;
            ray->side = 1;
            
            // check y limits
            if ((unsigned)*mapY > (unsigned)mapH) break;
        }
        
        // check if not free cell
        if (worldMap[*mapX][*mapY]) break;
        
        // second step
        if (*sideDistX < *sideDistY) {
            *sideDistX += deltaX;
            *mapX += stepX;
            ray->side = 0;
            if ((unsigned)*mapX > (unsigned)mapW) break;
        } 
        else {
            *sideDistY += deltaY;
            *mapY += stepY;
            ray->side = 1;
            if ((unsigned)*mapY > (unsigned)mapH) break;
        }
        if (worldMap[*mapX][*mapY]) break;
    }
}

// distance and height of walls
void CalculateWallDimensions(RayData *ray) {
    const double perpDist = ray->side * (ray->sideDistY - ray->deltaDistY)
                          + (1 - ray->side) * (ray->sideDistX - ray->deltaDistX);

    ray->perpWallDist = perpDist;

    const int lineHeight = (int)(screenHeight / perpDist);
    ray->lineHeight = lineHeight;

    int halfScreen = screenHeight >> 1;
    int drawStart = halfScreen - (lineHeight >> 1);
    int drawEnd   = halfScreen + (lineHeight >> 1);

    ray->drawStart = (drawStart < 0) ? 0 : drawStart;
    ray->drawEnd   = (drawEnd >= screenHeight) ? (screenHeight - 1) : drawEnd;
}

// color of the cell
void DetermineWallColor(RayData *ray) {
    switch(worldMap[ray->mapX][ray->mapY]) {
        case 1: ray->color = RED; break;
        case 2: ray->color = GREEN; break;
        case 3: ray->color = BLUE; break;
        case 4: ray->color = WHITE; break;
        case ENEMY: 
            ray->color = YELLOW;
            for (int i = 0; i < MAX_ENEMIES; i++) {
                if (ray->isCenterRay &&
                    enemies[i].active &&
                    (int)round(enemies[i].position.x) == ray->mapX &&
                    (int)round(enemies[i].position.y) == ray->mapY) {
                    hittedEnemy = i;
                    break;
                }
            }
            break;
            default: ray->color = YELLOW; break;
        }
        
        // shadow effect
        if ((ray->side != FREE_CELL) && (ray->side != ENEMY)) {
        ray->color.r = (ray->color.r >> 1) & GRAY_HEX;
        ray->color.g = (ray->color.g >> 1) & GRAY_HEX;
        ray->color.b = (ray->color.b >> 1) & GRAY_HEX;
    }
}

// TODO CHANGES
// RENDER IMAGES
void Render(Player *player) {
    RayData ray;

    /* O alvo de tiro deve pertencer a este quadro, nao ao quadro anterior. */
    hittedEnemy = -1;

    double rayDirX, rayDirY;
    BeginDrawing();
    ClearBackground(BLACK);

    // render each vertical column of the screen
    for (int x = 0; x < screenWidth; x++) {
        ray.isCenterRay = (x == screenWidth >> 1);
        
        CalculateRayDirection(player, x, &rayDirX, &rayDirY);
        InitializeRayData(player, &ray, rayDirX, rayDirY);
        PerformDDA(&ray);
        CalculateWallDimensions(&ray);
        DetermineWallColor(&ray);
        
        MyDrawLine(x, ray.drawStart, x, ray.drawEnd, ray.color);
    }
    
    DrawCrosshair();
    DrawScoreboard(&enemiesKilled);
    EndDrawing();
}
// TODO CHANGES
// CHANGE PLAYER POSITION AND CHECK IF PLAYER WANTS TO SHOOT
void UpdatePlayer(Player *player) {
    player->HandleMovement(player);

    player->HandleRotation(player);

    player->UpdateShooting(player);
}
// TODO CHANGES
void EndProcess() {
    ClearBackground(BLACK);
    GameOverMessage();
    CloseSystem();
    
}
// </FUNCTIONS>

#endif