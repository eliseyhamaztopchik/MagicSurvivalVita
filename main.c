#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#include <vita2d.h>

#define SCREEN_W 960
#define SCREEN_H 544
#define MAX_ENEMIES 48
#define MAX_SHOTS 24
#define MAX_GEMS 64
#define PI 3.14159265358979323846f

typedef struct { float x, y, vx, vy; int hp, alive; } Enemy;
typedef struct { float x, y, vx, vy; int alive; } Shot;
typedef struct { float x, y; int alive; } Gem;

static Enemy enemies[MAX_ENEMIES];
static Shot shots[MAX_SHOTS];
static Gem gems[MAX_GEMS];

static float playerX = 480.0f, playerY = 272.0f;
static float playerHP = 100.0f, playerMaxHP = 100.0f;
static float shotCooldown = 0.0f, spawnTimer = 0.0f;
static float elapsed = 0.0f;
static int level = 1, xp = 0, xpNext = 5, kills = 0;
static int damage = 1;
static int paused = 0;
static vita2d_pgf *font = NULL;

static float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static float dist2(float x1, float y1, float x2, float y2) {
    float dx=x2-x1, dy=y2-y1; return dx*dx+dy*dy;
}
static void draw_text(float x, float y, unsigned int color, const char *s) {
    vita2d_pgf_draw_text(font, x, y, color, 1.0f, s);
}
static void add_gem(float x, float y) {
    for (int i=0;i<MAX_GEMS;i++) if (!gems[i].alive) {
        gems[i].x=x; gems[i].y=y; gems[i].alive=1; return;
    }
}
static void add_enemy(void) {
    for (int i=0;i<MAX_ENEMIES;i++) if (!enemies[i].alive) {
        float a = ((float)rand() / RAND_MAX) * 2.0f * PI;
        float r = 390.0f;
        enemies[i].x = clampf(playerX + cosf(a)*r, 12, SCREEN_W-12);
        enemies[i].y = clampf(playerY + sinf(a)*r, 12, SCREEN_H-12);
        enemies[i].hp = 2 + (int)(elapsed / 90.0f);
        enemies[i].alive = 1;
        return;
    }
}
static int nearest_enemy(void) {
    int best=-1; float bestD=1.0e20f;
    for (int i=0;i<MAX_ENEMIES;i++) if (enemies[i].alive) {
        float d=dist2(playerX,playerY,enemies[i].x,enemies[i].y);
        if (d<bestD) { bestD=d; best=i; }
    }
    return best;
}
static void fire_at(int idx) {
    if (idx<0) return;
    float dx=enemies[idx].x-playerX, dy=enemies[idx].y-playerY;
    float len=sqrtf(dx*dx+dy*dy); if (len<1.0f) len=1.0f;
    for (int i=0;i<MAX_SHOTS;i++) if (!shots[i].alive) {
        shots[i].x=playerX; shots[i].y=playerY;
        shots[i].vx=dx/len*430.0f; shots[i].vy=dy/len*430.0f;
        shots[i].alive=1; return;
    }
}
static void level_up(void) {
    level++;
    xp -= xpNext;
    xpNext = 5 + level*3;
    damage++;
    playerMaxHP += 5.0f;
    playerHP = fminf(playerMaxHP, playerHP+15.0f);
}
static void reset_game(void) {
    memset(enemies,0,sizeof(enemies)); memset(shots,0,sizeof(shots)); memset(gems,0,sizeof(gems));
    playerX=480; playerY=272; playerHP=100; playerMaxHP=100;
    shotCooldown=0; spawnTimer=0; elapsed=0; level=1; xp=0; xpNext=5; kills=0; damage=1; paused=0;
}

int main(void) {
    srand(20261212);
    vita2d_init();
    font = vita2d_load_default_pgf();
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    reset_game();

    SceCtrlData pad;
    int wasStart=0, wasSelect=0;
    while (1) {
        sceCtrlPeekBufferPositive(0, &pad, 1);
        if (pad.buttons & SCE_CTRL_SELECT) sceKernelExitProcess(0);
        int startNow = !!(pad.buttons & SCE_CTRL_START);
        if (startNow && !wasStart) paused = !paused;
        wasStart = startNow;

        if (!paused && playerHP>0.0f) {
            float dt=1.0f/60.0f;
            elapsed += dt;
            float ax=((int)pad.lx-128)/127.0f;
            float ay=((int)pad.ly-128)/127.0f;
            float mag=sqrtf(ax*ax+ay*ay);
            if (mag>0.18f) {
                if (mag>1.0f) { ax/=mag; ay/=mag; }
                playerX += ax*230.0f*dt;
                playerY += ay*230.0f*dt;
            }
            playerX=clampf(playerX,16,SCREEN_W-16);
            playerY=clampf(playerY,42,SCREEN_H-16);

            spawnTimer -= dt;
            if (spawnTimer<=0) {
                add_enemy();
                float interval=clampf(1.25f-elapsed*0.003f,0.28f,1.25f);
                spawnTimer=interval;
            }
            shotCooldown -= dt;
            if (shotCooldown<=0) {
                fire_at(nearest_enemy());
                shotCooldown=clampf(0.72f-level*0.025f,0.20f,0.72f);
            }

            for (int i=0;i<MAX_ENEMIES;i++) if (enemies[i].alive) {
                float dx=playerX-enemies[i].x, dy=playerY-enemies[i].y;
                float len=sqrtf(dx*dx+dy*dy); if (len<1.0f) len=1.0f;
                enemies[i].x += dx/len*(42.0f+elapsed*0.12f)*dt;
                enemies[i].y += dy/len*(42.0f+elapsed*0.12f)*dt;
                if (len<23.0f) playerHP -= 13.0f*dt;
            }
            for (int i=0;i<MAX_SHOTS;i++) if (shots[i].alive) {
                shots[i].x += shots[i].vx*dt; shots[i].y += shots[i].vy*dt;
                if (shots[i].x<0 || shots[i].x>SCREEN_W || shots[i].y<0 || shots[i].y>SCREEN_H) shots[i].alive=0;
                for (int j=0;j<MAX_ENEMIES && shots[i].alive;j++) if (enemies[j].alive &&
                    dist2(shots[i].x,shots[i].y,enemies[j].x,enemies[j].y)<18.0f*18.0f) {
                    enemies[j].hp -= damage; shots[i].alive=0;
                    if (enemies[j].hp<=0) {
                        add_gem(enemies[j].x,enemies[j].y);
                        enemies[j].alive=0; kills++;
                    }
                }
            }
            for (int i=0;i<MAX_GEMS;i++) if (gems[i].alive) {
                float d=dist2(playerX,playerY,gems[i].x,gems[i].y);
                if (d<26.0f*26.0f) {
                    gems[i].alive=0; xp++;
                    if (xp>=xpNext) level_up();
                } else if (d<125.0f*125.0f) {
                    float dx=playerX-gems[i].x, dy=playerY-gems[i].y;
                    float len=sqrtf(dx*dx+dy*dy); if (len<1) len=1;
                    gems[i].x += dx/len*150.0f*dt;
                    gems[i].y += dy/len*150.0f*dt;
                }
            }
            playerHP=clampf(playerHP,0,playerMaxHP);
        } else if (playerHP<=0.0f && (pad.buttons & SCE_CTRL_CROSS)) {
            reset_game();
        }

        vita2d_start_drawing();
        vita2d_clear_screen();
        vita2d_draw_rectangle(0,0,SCREEN_W,SCREEN_H,RGBA8(12,16,27,255));

        /* Subtle arena grid */
        for (int x=0;x<SCREEN_W;x+=48) vita2d_draw_line(x,0,x,SCREEN_H,RGBA8(28,36,51,255));
        for (int y=0;y<SCREEN_H;y+=48) vita2d_draw_line(0,y,SCREEN_W,y,RGBA8(28,36,51,255));

        for (int i=0;i<MAX_GEMS;i++) if (gems[i].alive)
            vita2d_draw_rectangle(gems[i].x-4,gems[i].y-4,8,8,RGBA8(70,220,255,255));
        for (int i=0;i<MAX_SHOTS;i++) if (shots[i].alive)
            vita2d_draw_rectangle(shots[i].x-4,shots[i].y-4,8,8,RGBA8(255,230,110,255));
        for (int i=0;i<MAX_ENEMIES;i++) if (enemies[i].alive)
            vita2d_draw_rectangle(enemies[i].x-9,enemies[i].y-9,18,18,RGBA8(220,75,90,255));

        /* Player and aura */
        vita2d_draw_rectangle(playerX-15,playerY-15,30,30,RGBA8(70,155,255,90));
        vita2d_draw_rectangle(playerX-9,playerY-9,18,18,RGBA8(105,190,255,255));

        vita2d_draw_rectangle(18,16,230,12,RGBA8(55,35,43,255));
        vita2d_draw_rectangle(18,16,230.0f*(playerHP/playerMaxHP),12,RGBA8(230,70,90,255));
        vita2d_draw_rectangle(18,34,230,8,RGBA8(35,47,63,255));
        vita2d_draw_rectangle(18,34,230.0f*((float)xp/(float)xpNext),8,RGBA8(65,190,240,255));

        char buf[128];
        snprintf(buf,sizeof(buf),"LEVEL %d   XP %d/%d   DAMAGE %d",level,xp,xpNext,damage);
        draw_text(270,29,RGBA8(235,240,250,255),buf);
        snprintf(buf,sizeof(buf),"TIME %02d:%02d   KILLS %d", (int)elapsed/60, (int)elapsed%60, kills);
        draw_text(18,70,RGBA8(220,230,245,255),buf);
        draw_text(18,SCREEN_H-18,RGBA8(150,165,185,255),"LEFT STICK: MOVE    START: PAUSE    SELECT: EXIT");

        if (paused) {
            vita2d_draw_rectangle(0,0,SCREEN_W,SCREEN_H,RGBA8(0,0,0,150));
            draw_text(435,260,RGBA8(255,255,255,255),"PAUSED");
        }
        if (playerHP<=0.0f) {
            vita2d_draw_rectangle(0,0,SCREEN_W,SCREEN_H,RGBA8(0,0,0,190));
            draw_text(390,230,RGBA8(255,100,115,255),"RUN ENDED");
            snprintf(buf,sizeof(buf),"SURVIVED %02d:%02d   KILLS %d",(int)elapsed/60,(int)elapsed%60,kills);
            draw_text(330,265,RGBA8(245,245,245,255),buf);
            draw_text(350,310,RGBA8(190,210,235,255),"PRESS X TO RESTART");
        }

        vita2d_end_drawing();
        vita2d_swap_buffers();
        sceKernelDelayThread(16667);
    }

    vita2d_fini();
    sceKernelExitProcess(0);
    return 0;
}
