// AI-assisted GR8E69 reconstruction; private FELocalizer.cpp helpers.
// See docs/research/feng-packages.md.
int FEUpperCase(char);
static int CompareUpper(const short *wide, const char *text) {
    do {
        if ((unsigned short)(*wide + 128) <= 254) {
            int difference = FEUpperCase(*text) - FEUpperCase((char)*wide);
            if (difference) return difference;
        } else {
            return *text - *wide;
        }
    } while (*wide++ && *text++);
    return 0;
}
static int CompareUpperSubst(const short *wide, const char *text) {
    do {
        if ((unsigned short)(*wide + 128) <= 254) {
            if (*text) {
                int difference = FEUpperCase(*text) - FEUpperCase((char)*wide);
                if (difference) return difference;
            } else {
                return 0;
            }
        } else {
            if (*text) return *text - *wide;
            return 0;
        }
    } while (*wide++ && *text++);
    return 0;
}

static int WideToCharString(char *out, const short *wide) {
    if (!wide || !out) return 0;
    while (*wide) {
        if ((unsigned short)(*wide + 128) > 255) return 0;
        *out++ = *wide++;
    }
    *out = 0;
    return 1;
}
