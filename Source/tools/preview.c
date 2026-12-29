#include "../pixel.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    App a;
    Profile p = defaults();
    int scene = argc > 1 ? atoi(argv[1]) : 0;
    initApp(&a, &p, 98765);
    landscape();
    advance(&a, 175);
    if (scene == 1) {
        press(&a, ACTION);
        advance(&a, 835);
    }
    if (scene == 2) {
        press(&a, NEXT_MODE);
        a.p.cleared[1] = 4;
        press(&a, NEXT_STAGE);
        press(&a, NEXT_STAGE);
        press(&a, NEXT_STAGE);
    }
    if (scene == 3) {
        press(&a, PREV_MODE);
        press(&a, WRAP);
        press(&a, ACTION);
        advance(&a, 565);
    }
    if (scene == 4)
        press(&a, RECORDS);
    if (scene == 5)
        press(&a, GUIDE);
    if (scene == 6) {
        press(&a, ACTION);
        advance(&a, 1500);
    }
    if (scene == 7) {
        press(&a, ACTION);
        advance(&a, 850);
        press(&a, ACTION);
    }
    render(&a);
    printf("P6\n%d %d\n255\n", WIDTH, HEIGHT);
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++) {
            Color px = screen[y][x];
            putchar((px >> 16) & 255);
            putchar((px >> 8) & 255);
            putchar(px & 255);
        }
}
