#ifndef _CONFIG_H_
#define _CONFIG_H_

/* Backend padrao: coprocessador grafico da DE1-SoC.
 * Para depuracao com Raylib, compile com -DDOOM_BACKEND=DOOM_BACKEND_RAYLIB.
 */
#define DOOM_BACKEND_COPROC 1
#define DOOM_BACKEND_RAYLIB 2
#ifndef DOOM_BACKEND
#define DOOM_BACKEND DOOM_BACKEND_COPROC
#endif

#if DOOM_BACKEND == DOOM_BACKEND_COPROC
    #include "COPROC/COPROC.h"
#elif DOOM_BACKEND == DOOM_BACKEND_RAYLIB
    #include "DEBUG/DEBUG.h"
#else
    #error "DOOM_BACKEND invalido"
#endif

//<CONSTANTS>  
#define MOVE_SPEED 0.1f

#define MAX_ENEMIES 10
#define MIN_SPAWN_DISTANCE 8.0f
#define COLLISION_DIST 1.0f
#define ENEMY_SPEED 0.0f
#define ENEMY_SPAWN_RATE 800 // 1 to 1000 %d

#define CAMERA_FOV 66.0f

#define mapWidth 24
#define mapHeight 24

#define MYDBL_MAX 1e30
#define CROSSHAIR_COLOR PURPLE
#define CROSSHAIR_SIZE 5

#define GRAY_HEX 0x7F7F7F

//</CONSTANTS>

#endif