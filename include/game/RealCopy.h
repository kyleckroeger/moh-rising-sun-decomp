#ifndef GAME_REAL_COPY_H
#define GAME_REAL_COPY_H

// AI-assisted reconstruction of GR8E69's forward memory copy.
static inline void CopyForward(void *dest, const void *source, int length) {
    unsigned char *out = (unsigned char *)dest;
    const unsigned char *in = (const unsigned char *)source;
    unsigned int difference = (unsigned int)in - (unsigned int)out;
    if (!length || !difference)
        return;
    // Relative alignment selects a byte, halfword or word loop. Each
    // unrolled iteration reads all four values before the first store.
    if (difference & 1) {
        while (length >= 4) {
            int a = in[0], b = in[1], c = in[2], d = in[3];
            out[0] = a;
            out[1] = b;
            out[2] = c;
            out[3] = d;
            in += 4;
            out += 4;
            length -= 4;
        }
        while (length > 0) {
            *out++ = *in++;
            --length;
        }
    } else if (difference & 2) {
        const short *src = (const short *)in;
        short *dst = (short *)out;
        if (((unsigned int)in & 1) && length > 0) {
            *out = *in;
            --length;
            dst = (short *)(out + 1);
            src = (const short *)(in + 1);
        }
        while (length >= 8) {
            int a = src[0], b = src[1], c = src[2], d = src[3];
            dst[0] = a;
            dst[1] = b;
            dst[2] = c;
            dst[3] = d;
            src += 4;
            dst += 4;
            length -= 8;
        }
        while (length >= 2) {
            *dst++ = *src++;
            length -= 2;
        }
        if (length > 0)
            *(unsigned char *)dst = *(const unsigned char *)src;
    } else {
        if (((unsigned int)in & 1) && length > 0) {
            *out++ = *in++;
            --length;
        }
        if (((unsigned int)in & 2) && length >= 2) {
            *(short *)out = *(const short *)in;
            out += 2;
            in += 2;
            length -= 2;
        }
        const int *src = (const int *)in;
        int *dst = (int *)out;
        while (length >= 16) {
            int a = src[0], b = src[1], c = src[2], d = src[3];
            dst[0] = a;
            dst[1] = b;
            dst[2] = c;
            dst[3] = d;
            src += 4;
            dst += 4;
            length -= 16;
        }
        while (length >= 4) {
            *dst++ = *src++;
            length -= 4;
        }
        out = (unsigned char *)dst;
        in = (const unsigned char *)src;
        if (length >= 2) {
            *(short *)out = *(const short *)in;
            out += 2;
            in += 2;
            length -= 2;
        }
        if (length > 0)
            *out = *in;
    }
}

#endif
