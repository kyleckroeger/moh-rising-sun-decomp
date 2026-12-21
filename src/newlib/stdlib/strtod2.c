/* AI-assisted reconstruction from the GR8E69 strtod2.c interval.
 * This target uses single-precision scaling even though strtod returns double. */
extern int isspace();
extern int isdigit();
extern int *__errno(void);

static int maxExponent = 511;
static float powersOf10[] = {10.0, 1e2, 1e4, 1e8, 1e16, 1e32, 1e64, 1e128, 1e256};

double strtod(const char *input, char **end) {
    int negative, expNegative = 0;
    float value, scale;
    const char *p, *exponentStart;
    int c, exponent = 0, adjustment;
    int count, point;
    float *factor;

    p = input;
    while (isspace((unsigned char)*p))
        ++p;
    if (*p == '-') {
        negative = 1;
        ++p;
    } else {
        if (*p == '+')
            ++p;
        negative = 0;
    }

    point = -1;
    for (count = 0; ; ++count) {
        c = *p;
        if (!isdigit(c)) {
            if (c != '.' || point >= 0)
                break;
            point = count;
        }
        ++p;
    }
    exponentStart = p;
    p -= count;
    if (point < 0)
        point = count;
    else
        --count;
    if (count > 18) {
        adjustment = point - 18;
        count = 18;
    } else {
        adjustment = point - count;
    }

    if (count == 0) {
        value = 0.0;
        p = input;
        goto done;
    } else {
        int high = 0, low;
        for (; count > 9; --count) {
            c = *p++;
            if (c == '.')
                c = *p++;
            high = high * 10 + (c - '0');
        }
        low = 0;
        for (; count > 0; --count) {
            c = *p++;
            if (c == '.')
                c = *p++;
            low = low * 10 + (c - '0');
        }
        value = high * 1.0e9 + low;
    }

    p = exponentStart;
    if (*p == 'E' || *p == 'e') {
        ++p;
        if (*p == '-') {
            expNegative = 1;
            ++p;
        } else {
            if (*p == '+')
                ++p;
            expNegative = 0;
        }
        if (!isdigit((unsigned char)*p)) {
            p = exponentStart;
            goto done;
        }
        while (isdigit((unsigned char)*p)) {
            exponent = 10 * exponent + (*p++ - '0');
        }
    }
    if (expNegative)
        exponent = adjustment - exponent;
    else
        exponent = adjustment + exponent;
    if (exponent < 0) {
        expNegative = 1;
        exponent = -exponent;
    } else {
        expNegative = 0;
    }
    if (exponent > maxExponent) {
        exponent = maxExponent;
        *__errno() = 34;
    }
    scale = 1.0;
    for (factor = powersOf10; exponent != 0; exponent >>= 1, ++factor) {
        if (exponent & 1)
            scale *= *factor;
    }
    if (expNegative)
        value /= scale;
    else
        value *= scale;

done:
    if (end)
        *end = (char *)p;
    if (negative)
        return -value;
    return value;
}
