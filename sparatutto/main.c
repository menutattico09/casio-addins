#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/timer.h>
#include <gint/clock.h>
#include <stdio.h>
#include <stdlib.h>

#define RGB(r,g,b) ((((r)>>3)<<11)|(((g)>>2)<<5)|((b)>>3))
#define SPACE  RGB(8,10,24)
#define PANEL  RGB(22,26,50)
#define STAR1  RGB(70,78,110)
#define STAR2  RGB(130,140,175)
#define CYAN   RGB(60,210,240)
#define YELLOW RGB(255,230,60)
#define ORANGE RGB(255,140,30)
#define RED    RGB(235,60,70)
#define PINK   RGB(220,70,200)
#define GREEN  RGB(70,220,120)
#define WHITE  0xFFFF

#define X0 8
#define X1 387
#define Y0 4
#define Y1 218

typedef struct { int x, y, on; } Bul;
typedef struct { int x, y, w, h, hp, dx, on; } Obj;
typedef struct { int x, y, t, on; } Exp;

static volatile int frame = 0;

static int tick(void)
{
    frame = 1;
    return TIMER_CONTINUE;
}

static int hit(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh)
{
    return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

static void boom(Exp *ex, int x, int y)
{
    for(int i = 0; i < 10; i++)
        if(!ex[i].on) { ex[i].x = x; ex[i].y = y; ex[i].t = 0; ex[i].on = 1; return; }
}

static void wait_frames(int n)
{
    for(int i = 0; i < n; i++) { while(!frame) sleep(); frame = 0; }
}

static int intro(void)
{
    dclear(SPACE);
    drect(6, 4, 389, 28, CYAN);
    dprint_opt(197, 16, SPACE, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "SPARATUTTO");
    dprint_opt(197, 62, WHITE, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "Distruggi i nemici ed evita i loro colpi!");
    dprint_opt(197, 98, CYAN, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "Frecce: muovi la navicella");
    dprint_opt(197, 118, CYAN, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "EXE o SHIFT: spara (tieni premuto)");
    dprint_opt(197, 138, CYAN, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "F1: pausa        EXIT: esci");
    dprint_opt(197, 185, YELLOW, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "premi EXE per iniziare");
    dupdate();
    for(;;) {
        int k = getkey().key;
        if(k == KEY_EXE) return 1;
        if(k == KEY_EXIT) return 0;
    }
}

static int gameover(int score, int best)
{
    wait_frames(30);
    clearevents();
    dclear(SPACE);
    dprint_opt(197, 60, RED, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "GAME OVER");
    dprint_opt(197, 100, WHITE, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "Punti: %d", score);
    dprint_opt(197, 120, YELLOW, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "Record: %d", best);
    dprint_opt(197, 175, CYAN, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "EXE: rigioca        EXIT: esci");
    dupdate();
    for(;;) {
        int k = getkey().key;
        if(k == KEY_EXE) return 1;
        if(k == KEY_EXIT) return 0;
    }
}

static void draw_player(int px, int py, int fr)
{
    drect(px - 2, py - 8, px + 2, py, WHITE);
    drect(px - 6, py, px + 6, py + 10, CYAN);
    drect(px - 14, py + 4, px - 7, py + 12, CYAN);
    drect(px + 7, py + 4, px + 14, py + 12, CYAN);
    drect(px - 2, py + 11, px + 2, py + 11 + ((fr % 4) < 2 ? 4 : 7), ORANGE);
}

static void draw_enemy(const Obj *e)
{
    int big = e->w > 20;
    int col = big ? PINK : RED;
    drect(e->x, e->y, e->x + e->w - 1, e->y + e->h - 1, col);
    drect(e->x + 3, e->y + e->h - 5, e->x + e->w - 4, e->y + e->h - 1, SPACE);
    drect(e->x + e->w / 4 - 1, e->y + 4, e->x + e->w / 4 + 2, e->y + 7, WHITE);
    drect(e->x + e->w * 3 / 4 - 2, e->y + 4, e->x + e->w * 3 / 4 + 1, e->y + 7, WHITE);
    if(big)
        for(int i = 0; i < e->hp; i++)
            drect(e->x + 3 + i * 7, e->y - 4, e->x + 7 + i * 7, e->y - 2, GREEN);
}

static int game(int *best)
{
    Bul pb[10] = {{0}}, eb[8] = {{0}};
    Obj en[10] = {{0}};
    Exp ex[10] = {{0}};
    int star[24][3];
    for(int i = 0; i < 24; i++) {
        star[i][0] = X0 + rand() % (X1 - X0);
        star[i][1] = Y0 + rand() % (Y1 - Y0);
        star[i][2] = 1 + rand() % 3;
    }
    int px = 198, py = 190, lives = 3, score = 0, cool = 0;
    int spawn = 40, inv = 0, pause = 0, fr = 0;

    clearevents();
    for(;;) {
        while(!frame) sleep();
        frame = 0;
        fr++;

        key_event_t e;
        while((e = pollevent()).type != KEYEV_NONE)
            if(e.type == KEYEV_DOWN) {
                if(e.key == KEY_EXIT) return 0;
                if(e.key == KEY_F1) pause ^= 1;
            }

        int level = 1 + score / 150;

        if(!pause) {
            if(keydown(KEY_LEFT))  px -= 4;
            if(keydown(KEY_RIGHT)) px += 4;
            if(keydown(KEY_UP))    py -= 3;
            if(keydown(KEY_DOWN))  py += 3;
            if(px < X0 + 14) px = X0 + 14;
            if(px > X1 - 14) px = X1 - 14;
            if(py < 140) py = 140;
            if(py > Y1 - 18) py = Y1 - 18;

            if(cool > 0) cool--;
            if((keydown(KEY_EXE) || keydown(KEY_SHIFT)) && cool == 0)
                for(int i = 0; i < 10; i++)
                    if(!pb[i].on) { pb[i].x = px; pb[i].y = py - 10; pb[i].on = 1; cool = 7; break; }

            for(int i = 0; i < 24; i++) {
                star[i][1] += star[i][2];
                if(star[i][1] > Y1) { star[i][1] = Y0; star[i][0] = X0 + rand() % (X1 - X0); }
            }

            for(int i = 0; i < 10; i++)
                if(pb[i].on) { pb[i].y -= 7; if(pb[i].y < Y0) pb[i].on = 0; }

            if(--spawn <= 0) {
                for(int i = 0; i < 10; i++)
                    if(!en[i].on) {
                        int big = (rand() % 4 == 0);
                        en[i].w = big ? 28 : 18;
                        en[i].h = big ? 18 : 14;
                        en[i].hp = big ? 3 : 1;
                        en[i].x = X0 + rand() % (X1 - X0 - en[i].w);
                        en[i].y = Y0 + 20;
                        en[i].dx = (rand() % 2 ? 1 : -1) * (1 + rand() % 2);
                        en[i].on = 1;
                        break;
                    }
                spawn = 46 - level * 4;
                if(spawn < 14) spawn = 14;
            }

            for(int i = 0; i < 10; i++) {
                if(!en[i].on) continue;
                en[i].x += en[i].dx;
                if(en[i].x < X0 || en[i].x + en[i].w > X1) en[i].dx = -en[i].dx;
                en[i].y += (en[i].w > 20) ? 1 : 1 + level / 3;
                if(en[i].y > Y1) { en[i].on = 0; continue; }
                int rate = 140 - level * 10;
                if(rate < 40) rate = 40;
                if(rand() % rate == 0)
                    for(int k = 0; k < 8; k++)
                        if(!eb[k].on) {
                            eb[k].x = en[i].x + en[i].w / 2;
                            eb[k].y = en[i].y + en[i].h;
                            eb[k].on = 1;
                            break;
                        }
            }

            for(int k = 0; k < 8; k++)
                if(eb[k].on) { eb[k].y += 3 + level / 4; if(eb[k].y > Y1) eb[k].on = 0; }

            for(int i = 0; i < 10; i++) {
                if(!pb[i].on) continue;
                for(int j = 0; j < 10; j++) {
                    if(!en[j].on) continue;
                    if(hit(pb[i].x - 1, pb[i].y, 3, 8, en[j].x, en[j].y, en[j].w, en[j].h)) {
                        pb[i].on = 0;
                        if(--en[j].hp <= 0) {
                            en[j].on = 0;
                            score += (en[j].w > 20) ? 30 : 10;
                            boom(ex, en[j].x + en[j].w / 2, en[j].y + en[j].h / 2);
                        }
                        break;
                    }
                }
            }

            if(inv > 0) inv--;
            int dmg = 0;
            for(int k = 0; k < 8; k++)
                if(eb[k].on && hit(eb[k].x - 2, eb[k].y, 4, 7, px - 12, py - 8, 24, 22)) {
                    eb[k].on = 0; dmg = 1;
                }
            for(int j = 0; j < 10; j++)
                if(en[j].on && hit(en[j].x, en[j].y, en[j].w, en[j].h, px - 12, py - 8, 24, 22)) {
                    en[j].on = 0;
                    boom(ex, en[j].x + en[j].w / 2, en[j].y + en[j].h / 2);
                    dmg = 1;
                }
            if(dmg && inv == 0) {
                lives--;
                inv = 70;
                boom(ex, px, py);
                if(lives <= 0) {
                    if(score > *best) *best = score;
                    return gameover(score, *best);
                }
            }

            for(int i = 0; i < 10; i++)
                if(ex[i].on && ++ex[i].t > 9) ex[i].on = 0;
        }

        dclear(SPACE);
        for(int i = 0; i < 24; i++) {
            int s = star[i][2];
            drect(star[i][0], star[i][1], star[i][0] + (s > 1), star[i][1] + (s > 1),
                  s == 3 ? WHITE : (s == 2 ? STAR2 : STAR1));
        }
        for(int j = 0; j < 10; j++) if(en[j].on) draw_enemy(&en[j]);
        for(int i = 0; i < 10; i++)
            if(pb[i].on) drect(pb[i].x - 1, pb[i].y, pb[i].x + 1, pb[i].y + 7, YELLOW);
        for(int k = 0; k < 8; k++)
            if(eb[k].on) drect(eb[k].x - 2, eb[k].y, eb[k].x + 1, eb[k].y + 6, ORANGE);
        for(int i = 0; i < 10; i++)
            if(ex[i].on) {
                int s = 2 + ex[i].t * 2;
                int c = ex[i].t < 3 ? YELLOW : (ex[i].t < 6 ? ORANGE : RED);
                drect(ex[i].x - s, ex[i].y - s, ex[i].x + s, ex[i].y + s, c);
                if(ex[i].t > 2)
                    drect(ex[i].x - s + 4, ex[i].y - s + 4, ex[i].x + s - 4, ex[i].y + s - 4, SPACE);
            }
        if(inv == 0 || (inv / 4) % 2 == 0) draw_player(px, py, fr);

        drect(6, 4, 389, 20, PANEL);
        dprint_opt(12, 12, WHITE, C_NONE, DTEXT_LEFT, DTEXT_MIDDLE, "PUNTI %d", score);
        dprint_opt(197, 12, CYAN, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "LIVELLO %d", level);
        for(int i = 0; i < lives; i++) drect(378 - i * 14, 8, 386 - i * 14, 16, RED);
        if(pause)
            dprint_opt(197, 110, WHITE, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, "PAUSA   (F1 per riprendere)");
        dupdate();
    }
}

int main(void)
{
    int t = timer_configure(TIMER_ANY, 33000, GINT_CALL(tick));
    timer_start(t);

    if(intro()) {
        int best = 0;
        while(game(&best)) {}
    }
    timer_stop(t);
    return 1;
}