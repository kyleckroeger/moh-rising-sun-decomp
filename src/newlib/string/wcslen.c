/* AI-assisted SN library reconstruction from GR8E69. See docs/Newlib.md. */
unsigned int wcslen(const unsigned short *text)
{
    unsigned int length = 0;
    if (*text) {
        do {
            ++length;
            if (!*++text)
                break;
            ++length;
        } while (*++text);
    }
    return length;
}
