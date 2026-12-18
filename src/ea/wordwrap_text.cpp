// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "Font.h"
#include "Rcmp.h"

extern "C" {
void MEM_copy(void *, const void *, int);
void MEM_move(void *, const void *, int);
}

bool TestString(FONT *, float, char *);
bool TestString(FONT *, float, unsigned short *);
unsigned int StringLength(char *);
unsigned int StringLength(unsigned short *);

template <class T> unsigned int CountChar(T *text, T ch) {
    unsigned int count = 0;
    for (;; text++) {
        if (*text == ch)
            count++;
        if (!*text)
            break;
    }
    return count;
}

template <class T> unsigned int SetPointerChar(T *text, T ch, T **positions) {
    unsigned int count = 0;
    for (;; text++) {
        if (*text == ch)
            positions[count++] = text;
        if (!*text)
            break;
    }
    return count;
}

template <class T> void WordWrapStringT(FONT *font, float limit, T *text, T **result, bool *owned) {
    unsigned int length = StringLength(text) + 1;
    if (TestString(font, limit, text)) {
        *result = text;
        *owned = false;
        return;
    }
    // Keep room for inserted line breaks, including splits inside long words.
    T *copy = (T *)__builtin_alloca(length * 2 * sizeof(T));
    MEM_copy(copy, text, length * sizeof(T));
    unsigned int count = CountChar(copy, (T)' ');
    T **spaces = (T **)__builtin_alloca(count * sizeof(T *));
    SetPointerChar(copy, (T)' ', spaces);
    T *line = copy;
    unsigned int words = 0;
    unsigned int i = 0;
    while (true) {
        if (i < count)
            *spaces[i] = 0;
        words++;
        if (TestString(font, limit, line)) {
            if (i < count)
                *spaces[i] = ' ';
            else
                break;
            i++;
        } else if (words == 1) {
            if (i < count)
                *spaces[i] = ' ';
            unsigned int left = StringLength(line) + 1;
            for (unsigned int j = 1; j < left; ++j) {
                T saved = line[j];
                line[j] = 0;
                if (TestString(font, limit, line)) {
                    line[j] = saved;
                } else {
                    line[j] = saved;
                    // Shift the suffix, including its terminator, before inserting a break.
                    MEM_move(line + j, line + (j - 1), (left - j + 1) * sizeof(T));
                    if (j == 1) {
                        line[j] = '\n';
                        line += 2;
                    } else {
                        line[j - 1] = '\n';
                        line += j;
                    }
                    for (unsigned int k = i; k < count; k++)
                        spaces[k]++;
                    words = 0;
                    break;
                }
            }
        } else {
            *spaces[i - 1] = '\n';
            if (i < count)
                *spaces[i] = ' ';
            line = spaces[i - 1] + 1;
            words = 0;
        }
    }
    length = StringLength(copy) + 1;
    *result = (T *)RCMP::rcmp_sys.allocate("RCMP::WordWrapString", length * sizeof(T),
                                           0, 0, (int)RCMP::rcmp_sys.field8);
    MEM_copy(*result, copy, length * sizeof(T));
    *owned = true;
}

template unsigned int CountChar<char>(char *, char);
template unsigned int SetPointerChar<char>(char *, char, char **);
template void WordWrapStringT<char>(FONT *, float, char *, char **, bool *);
template unsigned int CountChar<unsigned short>(unsigned short *, unsigned short);
template unsigned int SetPointerChar<unsigned short>(unsigned short *, unsigned short, unsigned short **);
template void WordWrapStringT<unsigned short>(FONT *, float, unsigned short *, unsigned short **, bool *);
