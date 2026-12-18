// genroh.c - generate a test .roh file (assumed layout, see notes below)
//
// Build: gcc -O2 -Wall -o genroh genroh.c
// Usage: ./genroh [-j] [-t] [basename]
//   -j  fill the unused top 4 bits of each word with junk (should be ignored)
//   -t  write a truncated file (loader should reject it and return false)
//   basename defaults to "test" -> writes test.roh and test_expected.pgm

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 4000
#define H 2672

// 12-bit test pattern: horizontal ramp, white box top-left, black box bottom-right
// (the boxes make orientation/stride errors obvious)
static uint16_t sample(int x, int y)
{
    if (x < 200 && y < 200)
        return 4095;
    if (x >= W - 200 && y >= H - 200)
        return 0;
    return (uint16_t)((x * 4095L) / (W - 1));
}

int main(int argc, char **argv)
{
    int junk = 0, truncate = 0;
    const char *base = "test";

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-j"))
            junk = 1;
        else if (!strcmp(argv[i], "-t"))
            truncate = 1;
        else
            base = argv[i];
    }

    char rohPath[512], pgmPath[512];
    snprintf(rohPath, sizeof rohPath, "%s.roh", base);
    snprintf(pgmPath, sizeof pgmPath, "%s_expected.pgm", base);

    FILE *roh = fopen(rohPath, "wb");
    FILE *pgm = fopen(pgmPath, "wb");
    if (!roh || !pgm) {
        perror("fopen");
        return 1;
    }

    fprintf(pgm, "P5\n%d %d\n255\n", W, H);

    static uint8_t rohRow[W * 2];
    static uint8_t pgmRow[W];
    int rows = truncate ? H / 2 : H;

    srand(12345);

    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < W; x++) {
            uint16_t v = sample(x, y); // 12-bit value

            // what the loader should output: ((b0 >> 4) & 15) | ((b1 << 4) & 240)
            // = bits 11..4 of the little-endian word = top 8 bits of the 12-bit value
            pgmRow[x] = (uint8_t)(v >> 4);

            uint16_t word = v;
            if (junk)
                word |= (uint16_t)((rand() & 0xF) << 12); // bits 15..12, must be ignored

            rohRow[x * 2] = (uint8_t)(word & 0xFF); // little-endian
            rohRow[x * 2 + 1] = (uint8_t)(word >> 8);
        }
        if (fwrite(rohRow, 1, sizeof rohRow, roh) != sizeof rohRow
            || (!truncate && fwrite(pgmRow, 1, sizeof pgmRow, pgm) != sizeof pgmRow)) {
            perror("fwrite");
            return 1;
        }
    }

    fclose(roh);
    fclose(pgm);
    printf("wrote %s (%ld bytes)%s\n", rohPath, (long)rows * W * 2, truncate ? " [truncated]" : "");
    if (!truncate)
        printf("wrote %s (expected 8-bit output)\n", pgmPath);
    return 0;
}
