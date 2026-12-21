// AI-assisted GR8E69 reconstruction. See docs/Frontend.md.
#include <string.h>
#include <ctype.h>

struct ConfigSection {
    char *name, *begin, *end;
    ConfigSection() : name(0), begin(0), end(0) {}
};

int GetSkuType(unsigned char *data, int length) {
    const char *separator = "\r\n";
    ConfigSection sections[64];
    int count = 0;
    int game = 0;
    if (!data || length <= 0)
        return 0;
    // The game parses the padded disc buffer in place.
    data[length - 1] = '\n';
    char *p = strchr((char *)data, '[');
    while (p) {
        ++p;
        char *close = strchr(p, ']');
        if (!close)
            return 0;
        sections[count].name = p;
        *close++ = 0;
        sections[count].begin = close;
        sections[count].end = strchr(close, '[');
        p = sections[count].end;
        if (p)
            --sections[count].end;
        else
            sections[count].end = (char *)data + length;
        if (++count >= 64)
            return 0;
    }

    int i;
    for (i = 0; i < count; ++i) {
        if (!strcasecmp(sections[i].name, "game")) {
            game = i;
            break;
        }
    }
    if (game != i)
        return 0;

    char *value = 0;
    char *key = strstr(sections[game].begin, "sku");
    if (key) {
        char *line = strstr(key, separator);
        if (!line)
            line = sections[game].end;
        value = strchr(key, '=');
        if (!value)
            return 0;
        if (value < line) {
            ++value;
            while (isspace((signed char)*value))
                ++value;
        }
    }
    if (!value)
        return 0;

    // The original copies a fixed span before looking for the line terminator.
    char sku[40];
    memcpy(sku, value, 40);
    char *stop = strstr(sku, separator);
    if (stop)
        *stop = 0;
    if (!strcasecmp(sku, "us"))
        return 0;
    if (!strcasecmp(sku, "multi"))
        return 1;
    if (!strcasecmp(sku, "fre"))
        return 2;
    if (!strcasecmp(sku, "ger"))
        return 3;
    if (!strcasecmp(sku, "spa"))
        return 4;
    if (!strcasecmp(sku, "kr"))
        return 5;
    if (!strcasecmp(sku, "tw"))
        return 6;
    if (!strcasecmp(sku, "jp"))
        return 7;
    return 0;
}
