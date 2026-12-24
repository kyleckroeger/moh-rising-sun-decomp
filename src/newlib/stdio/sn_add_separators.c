/* AI-assisted reconstruction of the SN formatter helper from GR8E69.
 * See docs/Newlib.md for the inclusive scan and the caller's size contract. */
extern void *memcpy();

char *add_separators(char *out, char *begin, char *end, int *size) {
    /* The original reserves ten extra bytes before checking the pointers. */
    int length = end - begin + 10;
    struct { int kind; char *point; } fmt;
    char *buffer = (char *)__builtin_alloca(length);
    char *dst = buffer + length - 1;
    char *p;
    int digits = 0;

    if (!out || !begin || !end)
        return 0;

    fmt.kind = 0;
    fmt.point = end;
    for (p = begin; p <= end && fmt.kind != 2; ++p) {
        switch (*p) {
        case '.':
            fmt.point = p;
            if (!fmt.kind)
                fmt.kind = 1;
            break;
        case 'e':
        case 'E':
            fmt.kind = 2;
            break;
        }
    }
    if (fmt.kind == 2)
        return begin;

    /* Copy the end byte too, then omit it from the final byte count. */
    for (p = end; p > begin; --p) {
        *dst-- = *p;
        if (p <= fmt.point) {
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
