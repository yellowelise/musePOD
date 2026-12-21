/* Local, deterministic puzzle rules. No SDK, network or graphics dependency. */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>

enum { POD_GRID = 9, POD_EXIT = 70 };
typedef struct {
    uint32_t seed;
    uint8_t cells[81], sequence[24];
    int first, second, pos, round, score, moves, lit;
    bool finished, playing;
    uint32_t next;
} pod_game_t;

/* The four pads surround a neutral round counter. Leave the seams inert. */
enum { ECHO_GAP = 4, ECHO_INNER = 28, ECHO_OUTER = 128 };
static int echo_pad(int x, int y)
{
    int u = abs(x)-ECHO_GAP, v = abs(y)-ECHO_GAP;
    int r2 = u*u+v*v;
    if (u<0 || v<0 || r2<ECHO_INNER*ECHO_INNER || r2>ECHO_OUTER*ECHO_OUTER) return -1;
    return (y>0 ? 2 : 0)+(x>0);
}

static unsigned pod_random(uint32_t *seed, unsigned n)
{
    uint32_t s = *seed ? *seed : 1;
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    *seed = s;
    return s % n;
}

static unsigned game_random(pod_game_t *g, unsigned n)
{
    return pod_random(&g->seed,n);
}

static int tris_result(const uint8_t *b)
{
    const int lines[][3] = {{0,1,2},{3,4,5},{6,7,8},{0,3,6},{1,4,7},{2,5,8},{0,4,8},{2,4,6}};
    for (int i = 0; i < 8; ++i) {
        const int *l = lines[i];
        if (b[l[0]] && b[l[0]] == b[l[1]] && b[l[1]] == b[l[2]]) return b[l[0]];
    }
    for (int i = 0; i < 9; ++i) if (!b[i]) return 0;
    return 3;
}

static void tris_play(pod_game_t *g, int cell)
{
    uint8_t *b = g->cells;
    if (cell < 0 || cell >= 9 || b[cell] || tris_result(b)) return;
    b[cell] = 1;
    if (tris_result(b)) return;
    /* Win, block, then prefer the centre or a free square. */
    for (int side = 2; side; --side) {
        for (int i = 0; i < 9; ++i) if (!b[i]) {
            b[i] = side;
            if (tris_result(b) == side) { b[i] = 2; return; }
            b[i] = 0;
        }
    }
    int pick = 4;
    if (b[pick]) {
        unsigned count = 0;
        for (int i = 0; i < 9; ++i) if (!b[i] && !game_random(g, ++count)) pick = i;
    }
    b[pick] = 2;
}

static void lights_flip(pod_game_t *g, int i)
{
    for (int j = 0; j < 9; j++)
        if (abs(i/3 - j/3) + abs(i%3 - j%3) <= 1) g->cells[j] ^= 1;
}

static int lights_left(const pod_game_t *g)
{
    int n = 0;
    for (int i = 0; i < 9; ++i) n += g->cells[i];
    return n;
}

static void maze_make(pod_game_t *g)
{
    /* Iterative depth-first carving connects every odd cell, including the exit. */
    int stack[16] = {10}, top = 1;
    g->pos = 10;
    for (int i = 0; i < 81; i++) g->cells[i] = i == 10;
    while (top) {
        int at = stack[top-1], x = at % POD_GRID, y = at / POD_GRID;
        int dirs[4], n = 0;
        if (x > 1 && !g->cells[at-2]) dirs[n++] = -1;
        if (x < 7 && !g->cells[at+2]) dirs[n++] = 1;
        if (y > 1 && !g->cells[at-18]) dirs[n++] = -9;
        if (y < 7 && !g->cells[at+18]) dirs[n++] = 9;
        if (!n) { --top; continue; }
        int d = dirs[game_random(g, n)];
        g->cells[at+d] = g->cells[at+2*d] = 1;
        stack[top++] = at+2*d;
    }
}

static bool maze_move(pod_game_t *g, float dx, float dy)
{
    if (g->finished) return false;
    float x = dx < 0 ? -dx : dx, y = dy < 0 ? -dy : dy;
    if (x < 0.16f && y < 0.16f) return false;
    int d = x > y ? (dx > 0 ? 1 : -1) : (dy > 0 ? 9 : -9);
    if (!g->cells[g->pos+d]) return false;
    g->pos += d;
    g->moves++;
    g->finished = g->pos == POD_EXIT;
    return true;
}

static void pairs_make(pod_game_t *g)
{
    for (int i = 0; i < 12; ++i) {
        int j = game_random(g, i+1);
        g->cells[i] = g->cells[j];
        g->cells[j] = 1+i/2;
    }
    g->first = g->second = -1;
}

static void pairs_play(pod_game_t *g, int i, uint32_t now)
{
    if (g->second >= 0 || i == g->first || !g->cells[i]) return;
    if (g->first < 0) { g->first = i; return; }
    g->moves++;
    g->second = i;
    g->next = now + 650;
}

static void pairs_hide(pod_game_t *g)
{
    if (g->cells[g->first] == g->cells[g->second]) {
        g->cells[g->first] = g->cells[g->second] = 0;
        g->finished = ++g->score == 6;
    }
    g->first = g->second = -1;
}
