/* AI-assisted reconstruction of the SN formatter helper from GR8E69.
 * See docs/Newlib.md for the inclusive scan and the caller's size contract. */
extern void *memcpy();

#if defined(DECOMP_COMPARE)
char *add_separators(char *out, char *begin, char *end, int *size) {
    /* The original reserves ten extra bytes before checking the pointers. */
    int length = end - begin + 10;
    char *buffer = (char *)__builtin_alloca(length);
    char *dst = buffer + length - 1;
    char *p;
    char *point;
    int kind;
    int digits = 0;

    if (!out || !begin || !end)
        return 0;

    kind = 0;
    point = end;
    for (p = begin; p <= end && kind != 2; ++p) {
        switch (*p) {
        case '.':
            point = p;
            if (!kind)
                kind = 1;
            break;
        case 'e':
        case 'E':
            kind = 2;
            break;
        }
    }
    if (kind == 2)
        return begin;

    /* Copy the end byte too, then omit it from the final byte count. */
    for (p = end; p > begin; --p) {
        *dst-- = *p;
        if (p <= point) {
            if (digits % 3 == 0 && digits != 0) {
                *dst-- = ',';
                ++length;
            }
            ++digits;
        }
    }
    *dst = *p;
    length -= 10;
    memcpy(out, dst, length);
    *size = length;
    return out;
}
#endif
