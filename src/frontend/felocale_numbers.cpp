// AI-assisted GR8E69 reconstruction; private FELocalizer.cpp helpers.
// See docs/research/feng-packages.md.
// Inferred inline: the digit test sees the character widened by the call.
static inline bool IsDigit(char c) { return c >= '0' && c <= '9'; }
static int AtoI(const char *text) {
    int value = 0;
    if (!text) return 0;
    while (*text && IsDigit(*text)) value = value * 10 + (*text++ - '0');
    return value;
}
static char *ItoA(char *out, unsigned long value) {
    unsigned long power = 1;
    while (power <= value) power *= 10;
    for (power /= 10; power; power /= 10) {
        *out++ = value / power + '0';
        value %= power;
    }
    *out = 0;
    return out;
}
