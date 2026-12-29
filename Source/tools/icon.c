/* Rebuild the Windows icon from the same sprite used by the title bar.
   Run this helper on a little-endian host from the source directory. */
#include "../pixel.h"
#include <stdio.h>

static void w16(FILE *f, int n) {
    fputc(n & 255, f);
    fputc((n >> 8) & 255, f);
}
static void w32(FILE *f, int n) {
    w16(f, n);
    w16(f, n >> 16);
}
int main(void) {
    FILE *f = fopen("art/grove.ico", "wb");
    if (!f)
        return 1;
    const int sizes[] = {16, 32, 48, 64, 128, 256};
    int offset = 6 + 16 * 6;
    w16(f, 0);
    w16(f, 1);
    w16(f, 6);
    for (int i = 0; i < 6; i++) {
        int n = sizes[i], stride = (n + 31) / 32 * 4, len = 40 + 4 * n * n + stride * n;
        w16(f, 257 * (n % 256));
        w16(f, 0);
        w16(f, 1);
        w16(f, 32);
        w32(f, len);
        w32(f, offset);
        offset += len;
    }
    mascot(0, 1, 1);
    for (int i = 0; i < 6; i++) {
        int n = sizes[i];
        w32(f, 40);
        w32(f, n);
        w32(f, n * 2);
        w16(f, 1);
        w16(f, 32);
        w32(f, 0);
        w32(f, 4 * n * n);
        for (int j = 0; j < 4; j++)
            w32(f, 0);
        for (int y = n - 1; y >= 0; y--)
            for (int x = 0; x < n; x++) {
                Color c = screen[(y * 20 + 10) / n][(x * 20 + 10) / n];
                if (c)
                    c |= 0xff000000u;
                fwrite(&c, 4, 1, f);
            }
        for (int j = 0; j < n * ((n + 31) / 32) * 4; j++)
            fputc(0, f);
    }
    return fclose(f) != 0;
}
