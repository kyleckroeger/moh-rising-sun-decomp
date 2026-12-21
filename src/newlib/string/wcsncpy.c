/* AI-assisted SN library reconstruction from GR8E69. See docs/Newlib.md. */
extern unsigned int wcslen(const unsigned short *);
extern void *memcpy();

unsigned short *wcsncpy(unsigned short *dest, const unsigned short *src, unsigned int count)
{
    unsigned int length = wcslen(src);
    int truncated = 0;
    if (length >= count) {
        length = count;
        truncated = 1;
    }
    memcpy(dest, src, length * sizeof(*dest));
    if (!truncated)
        dest[length] = 0;
    return dest;
}
