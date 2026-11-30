#ifndef _DEBUG_H_
#define _DEBUG_H_
#include <raylib.h>
#include <stdio.h>

#define screenWidth 800
#define screenHeight 600


// DRAW SCOREBOARD
void DrawScoreboard(int* enemiesKilled) {
    DrawFPS(10, 70);
    DrawText(TextFormat("%d", *enemiesKilled), 10, 100, 20, PURPLE);
}

// INITIALIZE SYSTEM
void InitSystem() {   
    InitWindow(screenWidth, screenHeight, "Mini Doom View");
    DisableCursor();
    SetTargetFPS(60);
}

void GameOverMessage() {
    printf("Game Over\n");
}

void CloseSystem() {
    CloseWindow();
}

#endif