#ifndef QTCODEC_H
#define QTCODEC_H

#include <stdint.h>

/*
 * Compressors for movies. The pictures have 16 bits per pixel: 5 bits for red,
 * green and blue, the high byte first.
 */
typedef struct QTCodec {
    uint32_t type;
    const char* name;
    short depth;
    long (*max_size)(int width, int height);
    /* Returns the size of the compressed picture. */
    long (*compress)(const unsigned char* pixels, int row_bytes, int width, int height, unsigned char* out);
} QTCodec;

/* Returns NULL if there is no such compressor. */
const QTCodec* QTFindCodec(uint32_t type);

#endif /* QTCODEC_H */
