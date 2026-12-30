/*
 * Compressors for movies, see qtcodec.h.
 */
#include "qtcodec.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#define TYPE(a, b, c, d) (((uint32_t)(a) << 24) | ((b) << 16) | ((c) << 8) | (d))

static unsigned int GetPixel(const unsigned char* p) {
    return p[0] << 8 | p[1];
}

static unsigned char* Put16(unsigned char* out, unsigned int value) {
    *out++ = (unsigned char)(value >> 8);
    *out++ = (unsigned char)value;
    return out;
}

static unsigned char* Put32(unsigned char* out, unsigned long value) {
    out = Put16(out, (unsigned int)(value >> 16) & 0xffff);
    return Put16(out, (unsigned int)value & 0xffff);
}

/* --------------------- "raw ": no compression, red, green and blue bytes --- */

static long RawMaxSize(int width, int height) {
    return 3L * width * height;
}

static long RawCompress(const unsigned char* pixels, int row_bytes, int width, int height, unsigned char* out) {
    int x;
    int y;

    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            unsigned int pixel = GetPixel(pixels + (long)row_bytes * y + 2 * x);

            *out++ = (unsigned char)((pixel >> 10 & 31) * 255 / 31);
            *out++ = (unsigned char)((pixel >> 5 & 31) * 255 / 31);
            *out++ = (unsigned char)((pixel & 31) * 255 / 31);
        }
    }
    return RawMaxSize(width, height);
}

/* ------------------------- "rle ": Animation, runs of the same pixel --- */

static long AnimationMaxSize(int width, int height) {
    return 16 + height * (2L * width + width / 127 + 4);
}

static long AnimationCompress(const unsigned char* pixels, int row_bytes, int width, int height, unsigned char* out) {
    unsigned char* p = out + 4;
    int x;
    int y;

    p = Put16(p, 0); /* The whole picture */
    for (y = 0; y < height; y++) {
        const unsigned char* row = pixels + (long)row_bytes * y;

        *p++ = 1; /* From the first pixel on */
        for (x = 0; x < width;) {
            int left = width - x;
            int count = 1;

            while (count < left && count < 128 && GetPixel(row + 2 * (x + count)) == GetPixel(row + 2 * x))
                count++;
            if (count > 1) {
                *p++ = (unsigned char)-count;
                p = Put16(p, GetPixel(row + 2 * x));
            } else {
                /* Different pixels, up to the next run of three */
                while (count < left && count < 127
                    && !(count + 2 < left
                        && GetPixel(row + 2 * (x + count)) == GetPixel(row + 2 * (x + count + 1))
                        && GetPixel(row + 2 * (x + count)) == GetPixel(row + 2 * (x + count + 2)))) {
                    count++;
                }
                *p++ = (unsigned char)count;
                memcpy(p, row + 2 * x, 2 * count);
                p += 2 * count;
            }
            x += count;
        }
        *p++ = 0xff; /* End of the row */
    }
    *p++ = 0; /* End of the picture */
    Put32(out, (unsigned long)(p - out));
    return (long)(p - out);
}

/* --------------- "rpza": Video, four colours for four by four pixels --- */

static long VideoMaxSize(int width, int height) {
    return 4 + 9L * ((width + 3) / 4) * ((height + 3) / 4);
}

static int ColourDistance(const int* a, const int* b) {
    int r = a[0] - b[0];
    int g = a[1] - b[1];
    int bl = a[2] - b[2];

    return r * r + g * g + bl * bl;
}

static long VideoCompress(const unsigned char* pixels, int row_bytes, int width, int height, unsigned char* out) {
    unsigned char* p = out + 4;
    int bx;
    int by;

    for (by = 0; by < height; by += 4) {
        for (bx = 0; bx < width; bx += 4) {
            int block[16][3];
            int colours[4][3];
            int first = 0;
            int second = 0;
            int best = -1;
            int i;
            int j;
            int k;

            for (i = 0; i < 16; i++) {
                int x = bx + i % 4 < width ? bx + i % 4 : width - 1;
                int y = by + i / 4 < height ? by + i / 4 : height - 1;
                unsigned int pixel = GetPixel(pixels + (long)row_bytes * y + 2 * x);

                block[i][0] = pixel >> 10 & 31;
                block[i][1] = pixel >> 5 & 31;
                block[i][2] = pixel & 31;
            }
            /* The two pixels that differ most, and two colours between them */
            for (i = 0; i < 16; i++) {
                for (j = i; j < 16; j++) {
                    int distance = ColourDistance(block[i], block[j]);

                    if (distance > best) {
                        best = distance;
                        first = i;
                        second = j;
                    }
                }
            }
            if (best == 0) {
                *p++ = 0xa0; /* One block of one colour */
                p = Put16(p, block[0][0] << 10 | block[0][1] << 5 | block[0][2]);
                continue;
            }
            for (k = 0; k < 3; k++) {
                int a = block[first][k];
                int b = block[second][k];

                colours[3][k] = a;
                colours[2][k] = (21 * a + 11 * b) >> 5;
                colours[1][k] = (11 * a + 21 * b) >> 5;
                colours[0][k] = b;
            }
            *p++ = 0xc0; /* One block of four colours */
            p = Put16(p, colours[3][0] << 10 | colours[3][1] << 5 | colours[3][2]);
            p = Put16(p, colours[0][0] << 10 | colours[0][1] << 5 | colours[0][2]);
            for (i = 0; i < 16; i += 4) {
                unsigned int bits = 0;

                for (j = 0; j < 4; j++) {
                    int nearest = 0;

                    for (k = 1; k < 4; k++) {
                        if (ColourDistance(block[i + j], colours[k]) < ColourDistance(block[i + j], colours[nearest]))
                            nearest = k;
                    }
                    bits = bits << 2 | nearest;
                }
                *p++ = (unsigned char)bits;
            }
        }
    }
    Put32(out, 0xe1000000ul | (unsigned long)(p - out));
    return (long)(p - out);
}

/* ----------------------------------------------- "jpeg": Photo - JPEG --- */

/* The tables of the JPEG standard, annex K, for a quality of 75 % */
static const unsigned char gLuminance_quantisation[64] = {
    8, 6, 5, 8, 12, 20, 26, 31, 6, 6, 7, 10, 13, 29, 30, 28, 7, 7, 8, 12, 20, 29, 35, 28, 7, 9, 11, 15, 26, 44, 40, 31,
    9, 11, 19, 28, 34, 55, 52, 39, 12, 18, 28, 32, 41, 52, 57, 46, 25, 32, 39, 44, 52, 61, 60, 51, 36, 46, 48, 49, 56, 50, 52, 50,
};
static const unsigned char gChrominance_quantisation[64] = {
    9, 9, 12, 24, 50, 50, 50, 50, 9, 11, 13, 33, 50, 50, 50, 50, 12, 13, 28, 50, 50, 50, 50, 50, 24, 33, 50, 50, 50, 50, 50, 50,
    50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50,
};
static const unsigned char gZigzag[64] = {
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
};

/* Huffman tables: the number of codes with 1 to 16 bits, then the values */
static const unsigned char gLuminance_dc[] = {
    0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
};
static const unsigned char gChrominance_dc[] = {
    0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
};
static const unsigned char gLuminance_ac[] = {
    0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7d,
    0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07, 0x22, 0x71, 0x14, 0x32, 0x81, 0x91,
    0xa1, 0x08, 0x23, 0x42, 0xb1, 0xc1, 0x15, 0x52, 0xd1, 0xf0, 0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0a, 0x16, 0x17, 0x18, 0x19, 0x1a,
    0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x53,
    0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79,
    0x7a, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0xa2, 0xa3, 0xa4, 0xa5,
    0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9,
    0xca, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xe1, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xf1, 0xf2,
    0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa,
};
static const unsigned char gChrominance_ac[] = {
    0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, 0x77,
    0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71, 0x13, 0x22, 0x32, 0x81, 0x08, 0x14,
    0x42, 0x91, 0xa1, 0xb1, 0xc1, 0x09, 0x23, 0x33, 0x52, 0xf0, 0x15, 0x62, 0x72, 0xd1, 0x0a, 0x16, 0x24, 0x34, 0xe1, 0x25, 0xf1, 0x17,
    0x18, 0x19, 0x1a, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a,
    0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78,
    0x79, 0x7a, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0xa2, 0xa3,
    0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7,
    0xc8, 0xc9, 0xca, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xf2,
    0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa,
};

typedef struct HuffmanTable {
    unsigned short code[256];
    unsigned char length[256];
} HuffmanTable;

typedef struct BitWriter {
    unsigned char* out;
    unsigned long bits;
    int count;
} BitWriter;

static void BuildHuffmanTable(HuffmanTable* table, const unsigned char* spec) {
    const unsigned char* value = spec + 16;
    unsigned int code = 0;
    int length;
    int i;

    memset(table, 0, sizeof(*table));
    for (length = 1; length <= 16; length++) {
        for (i = 0; i < spec[length - 1]; i++) {
            table->code[*value] = (unsigned short)code++;
            table->length[*value++] = (unsigned char)length;
        }
        code <<= 1;
    }
}

static void PutBits(BitWriter* writer, unsigned int value, int count) {
    writer->bits = writer->bits << count | value;
    writer->count += count;
    while (writer->count >= 8) {
        unsigned char byte = (unsigned char)(writer->bits >> (writer->count - 8));

        *writer->out++ = byte;
        if (byte == 0xff)
            *writer->out++ = 0;
        writer->count -= 8;
    }
    writer->bits &= (1ul << writer->count) - 1;
}

/* A number is stored as its length in bits and the bits. */
static void PutNumber(BitWriter* writer, const HuffmanTable* table, int zeros, int number) {
    unsigned int size = number < 0 ? -number : number;
    int length = 0;

    while (size >> length)
        length++;
    PutBits(writer, table->code[zeros << 4 | length], table->length[zeros << 4 | length]);
    if (length != 0)
        PutBits(writer, (number < 0 ? number - 1 : number) & ((1u << length) - 1), length);
}

static void TransformBlock(const float* block, const unsigned char* quantisation, const float cosine[8][8], int* result) {
    float rows[64];
    int u;
    int v;
    int i;

    for (v = 0; v < 8; v++) {
        for (u = 0; u < 8; u++) {
            float sum = 0.f;

            for (i = 0; i < 8; i++)
                sum += block[8 * v + i] * cosine[u][i];
            rows[8 * v + u] = sum;
        }
    }
    for (v = 0; v < 8; v++) {
        for (u = 0; u < 8; u++) {
            float sum = 0.f;

            for (i = 0; i < 8; i++)
                sum += rows[8 * i + u] * cosine[v][i];
            result[8 * v + u] = (int)floor(sum / quantisation[8 * v + u] + .5f);
        }
    }
}

static void PutBlock(BitWriter* writer, const int* block, int* last_dc, const HuffmanTable* dc, const HuffmanTable* ac) {
    int zeros = 0;
    int i;

    PutNumber(writer, dc, 0, block[0] - *last_dc);
    *last_dc = block[0];
    for (i = 1; i < 64; i++) {
        int number = block[gZigzag[i]];

        if (number == 0) {
            zeros++;
            continue;
        }
        for (; zeros > 15; zeros -= 16)
            PutBits(writer, ac->code[0xf0], ac->length[0xf0]);
        PutNumber(writer, ac, zeros, number);
        zeros = 0;
    }
    if (zeros != 0)
        PutBits(writer, ac->code[0], ac->length[0]);
}

static unsigned char* PutHuffmanTable(unsigned char* p, int id, const unsigned char* spec) {
    int size = 16;
    int i;

    for (i = 0; i < 16; i++)
        size += spec[i];
    p = Put16(p, 0xffc4);
    p = Put16(p, 3 + size);
    *p++ = (unsigned char)id;
    memcpy(p, spec, size);
    return p + size;
}

static unsigned char* PutQuantisationTable(unsigned char* p, int id, const unsigned char* table) {
    int i;

    p = Put16(p, 0xffdb);
    p = Put16(p, 67);
    *p++ = (unsigned char)id;
    for (i = 0; i < 64; i++)
        *p++ = table[gZigzag[i]];
    return p;
}

static long JPEGMaxSize(int width, int height) {
    /* A block has 64 numbers with at most 26 bits, and every byte may need a second one. */
    return 1024 + 3L * ((width + 7) / 8) * ((height + 7) / 8) * 64 * 26 / 8 * 2;
}

static long JPEGCompress(const unsigned char* pixels, int row_bytes, int width, int height, unsigned char* out) {
    static const unsigned char jfif[] = { 0xff, 0xe0, 0, 16, 'J', 'F', 'I', 'F', 0, 1, 1, 0, 0, 1, 0, 1, 0, 0 };
    static const unsigned char scan[] = { 0xff, 0xda, 0, 12, 3, 1, 0x00, 2, 0x11, 3, 0x11, 0, 63, 0 };
    HuffmanTable luminance_dc;
    HuffmanTable luminance_ac;
    HuffmanTable chrominance_dc;
    HuffmanTable chrominance_ac;
    BitWriter writer = { NULL };
    float cosine[8][8];
    int last_dc[3] = { 0 };
    unsigned char* p = out;
    int bx;
    int by;
    int i;
    int c;

    for (c = 0; c < 8; c++) {
        for (i = 0; i < 8; i++)
            cosine[c][i] = (float)((c == 0 ? 0.353553390593 : 0.5) * cos((2 * i + 1) * c * 3.14159265358979 / 16.));
    }
    BuildHuffmanTable(&luminance_dc, gLuminance_dc);
    BuildHuffmanTable(&luminance_ac, gLuminance_ac);
    BuildHuffmanTable(&chrominance_dc, gChrominance_dc);
    BuildHuffmanTable(&chrominance_ac, gChrominance_ac);

    p = Put16(p, 0xffd8);
    memcpy(p, jfif, sizeof(jfif));
    p += sizeof(jfif);
    p = PutQuantisationTable(p, 0, gLuminance_quantisation);
    p = PutQuantisationTable(p, 1, gChrominance_quantisation);
    p = Put16(p, 0xffc0); /* Frame with three components of the same size */
    p = Put16(p, 17);
    *p++ = 8;
    p = Put16(p, height);
    p = Put16(p, width);
    *p++ = 3;
    for (c = 0; c < 3; c++) {
        *p++ = (unsigned char)(c + 1);
        *p++ = 0x11;
        *p++ = c != 0;
    }
    p = PutHuffmanTable(p, 0x00, gLuminance_dc);
    p = PutHuffmanTable(p, 0x10, gLuminance_ac);
    p = PutHuffmanTable(p, 0x01, gChrominance_dc);
    p = PutHuffmanTable(p, 0x11, gChrominance_ac);
    memcpy(p, scan, sizeof(scan));

    writer.out = p + sizeof(scan);
    for (by = 0; by < height; by += 8) {
        for (bx = 0; bx < width; bx += 8) {
            float block[3][64];

            for (i = 0; i < 64; i++) {
                int x = bx + i % 8 < width ? bx + i % 8 : width - 1;
                int y = by + i / 8 < height ? by + i / 8 : height - 1;
                unsigned int pixel = GetPixel(pixels + (long)row_bytes * y + 2 * x);
                float r = (pixel >> 10 & 31) * (255.f / 31.f);
                float g = (pixel >> 5 & 31) * (255.f / 31.f);
                float b = (pixel & 31) * (255.f / 31.f);

                block[0][i] = .299f * r + .587f * g + .114f * b - 128.f;
                block[1][i] = -.168736f * r - .331264f * g + .5f * b;
                block[2][i] = .5f * r - .418688f * g - .081312f * b;
            }
            for (c = 0; c < 3; c++) {
                int result[64];

                TransformBlock(block[c], c == 0 ? gLuminance_quantisation : gChrominance_quantisation, cosine, result);
                PutBlock(&writer, result, &last_dc[c], c == 0 ? &luminance_dc : &chrominance_dc, c == 0 ? &luminance_ac : &chrominance_ac);
            }
        }
    }
    PutBits(&writer, 0x7f, 7); /* Fills the last byte */
    p = Put16(writer.out, 0xffd9);
    return (long)(p - out);
}

const QTCodec* QTFindCodec(uint32_t type) {
    static const QTCodec codecs[] = {
        { TYPE('r', 'l', 'e', ' '), "Animation", 16, AnimationMaxSize, AnimationCompress },
        { TYPE('r', 'p', 'z', 'a'), "Video", 16, VideoMaxSize, VideoCompress },
        { TYPE('j', 'p', 'e', 'g'), "Photo - JPEG", 24, JPEGMaxSize, JPEGCompress },
        { TYPE('r', 'a', 'w', ' '), "None", 24, RawMaxSize, RawCompress },
    };
    size_t i;

    for (i = 0; i < sizeof(codecs) / sizeof(codecs[0]); i++) {
        if (codecs[i].type == type)
            return &codecs[i];
    }
    return NULL;
}
