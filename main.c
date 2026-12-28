#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xenos/xenos.h>
#include <console/console.h>
#include <input/input.h>
#include <usb/usbmain.h>
#include <time/time.h>

#define W 41
#define H 15
#define TOP 5
#define BOT 9
#define MATCH 1200

static int px, py, cx, cy, bx, by, vx, vy, owner, cool, k1, k2;

static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int sgn(int v) { return (v > 0) - (v < 0); }
static int near(int x, int y) { return abs(x - bx) <= 1 && abs(y - by) <= 1; }

static void kickoff(void) {
    px = 12; cx = 28; py = cy = H / 2;
    bx = W / 2; by = H / 2;
    vx = vy = owner = cool = 0;
    k1 = k2 = H / 2;
}

int main(void) {
    xenos_init(VIDEO_MODE_AUTO);
    console_init();
    usb_init();

    struct controller_data_s pad;
    int you = 0, cpu = 0, t = 0, playing = 0, oldA = 0;
    kickoff();

    while (1) {
        usb_do_poll();
        memset(&pad, 0, sizeof(pad));
        get_controller_data(&pad, 0);

        if (!playing) {
            console_clrscr();
            printf("\n\n    FOOTBALL 360\n\n    You %d - %d CPU\n\n", you, cpu);
            printf("    Move: D-pad / Left stick    Shoot: A\n\n    Press START\n");
            if (pad.start) { you = cpu = t = 0; playing = 1; kickoff(); }
            mdelay(100);
            continue;
        }

        int dx = pad.right - pad.left;
        int dy = pad.down - pad.up;
        if (pad.s1_x > 12000) dx = 1;
        if (pad.s1_x < -12000) dx = -1;
        if (pad.s1_y > 12000) dy = -1;
        if (pad.s1_y < -12000) dy = 1;

        t++;
        px = clamp(px + dx, 2, W - 3);
        py = clamp(py + dy, 0, H - 1);

        /* CPU player */
        if (t % 3 != 0) {
            int tx = owner == 2 ? 8 : bx;
            int ty = owner == 2 ? H / 2 : by;
            if (t % 2 == 0) {
                cx = clamp(cx + sgn(tx - cx), 2, W - 3);
                cy = clamp(cy + sgn(ty - cy), 0, H - 1);
            }
        }

        /* take or steal the ball */
        if (cool > 0) cool--;
        if (cool == 0) {
            if (owner != 1 && near(px, py) && (owner == 0 || rand() % 4 == 0)) { owner = 1; cool = 6; }
            else if (owner != 2 && near(cx, cy) && (owner == 0 || rand() % 10 == 0)) { owner = 2; cool = 8; }
        }

        /* shooting */
        if (owner == 1 && pad.a && !oldA) {
            vx = 1; vy = dy; owner = 0; cool = 8;
        }
        oldA = pad.a;
        if (owner == 2 && cx < 16 && rand() % 5 == 0) {
            vx = -1; vy = rand() % 3 - 1; owner = 0; cool = 8;
        }

        if (owner == 1) { bx = px + 1; by = py; vx = vy = 0; }
        if (owner == 2) { bx = cx - 1; by = cy; vx = vy = 0; }

        /* goalkeepers */
        if (t % 4 == 0) {
            k1 = clamp(k1 + sgn(by - k1), TOP, BOT);
            k2 = clamp(k2 + sgn(by - k2), TOP, BOT);
        }

        /* ball moves two steps per frame */
        int goal = 0;
        for (int i = 0; i < 2 && !goal; i++) {
            if (owner == 0) {
                bx += vx;
                if (i == 0) by += vy;
                if (by <= 0) { by = 0; vy = 1; }
                if (by >= H - 1) { by = H - 1; vy = -1; }
            }
            if (bx <= 1 && by == k1) { owner = 0; bx = 2; vx = 1; vy = rand() % 3 - 1; cool = 4; }
            else if (bx >= W - 2 && by == k2) { owner = 0; bx = W - 3; vx = -1; vy = rand() % 3 - 1; cool = 4; }
            else if (bx <= 0) {
                if (by >= TOP && by <= BOT) goal = 2;
                else { bx = 1; vx = 1; }
            } else if (bx >= W - 1) {
                if (by >= TOP && by <= BOT) goal = 1;
                else { bx = W - 2; vx = -1; }
            }
        }

        /* draw */
        console_clrscr();
        printf("\n    YOU %d - %d CPU    Time: %d\n", you, cpu, (MATCH - t) / 12);
        printf("    +-----------------------------------------+\n");
        for (int y = 0; y < H; y++) {
            char line[W + 1];
            memset(line, ' ', W);
            line[W] = 0;
            line[W / 2] = ':';
            line[1] = y == k1 ? 'K' : ' ';
            line[W - 2] = y == k2 ? 'K' : ' ';
            if (y == py) line[px] = 'P';
            if (y == cy) line[cx] = 'C';
            if (y == by) line[clamp(bx, 0, W - 1)] = 'o';
            char side = (y >= TOP && y <= BOT) ? '=' : '|';
            printf("    %c%s%c\n", side, line, side);
        }
        printf("    +-----------------------------------------+\n");

        if (goal) {
            if (goal == 1) you++; else cpu++;
            printf("\n              GOOOOAL!\n");
            mdelay(1500);
            kickoff();
        }
        if (t >= MATCH) playing = 0;
        mdelay(70);
    }
    return 0;
}
