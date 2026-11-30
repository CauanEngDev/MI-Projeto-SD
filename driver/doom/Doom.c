#include <stdbool.h>

#include "basis.h"

int main(void) {
    bool close = false;
    Player player;

    InitSystem();
    InitPlayer(&player);
    InitEnemies();

    while (!ShouldClose(close)) {
        UpdatePlayer(&player);
        SpawnEnemy(&player);
        close = UpdateEnemies(&player);
        Render(&player);
    }
    EndProcess();
    return 0;
}