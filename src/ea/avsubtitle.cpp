// The movie player's subtitles (avsubtitle.cpp): the list, sorted by frame, the reader of its text file, and one subtitle.
// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "RcmpSubtitle.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

namespace RCMP {
inline void *AV_SUBTITLE::operator new[](unsigned int size) { return rcmp_sys.Allocate("", size); }

AV_SUBTITLE_ARRAY::AV_SUBTITLE_ARRAY() {
    subtitles = 0;
    count = 0;
}

AV_SUBTITLE_ARRAY::~AV_SUBTITLE_ARRAY() {
    if (subtitles) {
        delete[] subtitles;
        subtitles = 0;
    }
    count = 0;
}

AV_SUBTITLE *AV_SUBTITLE_ARRAY::GetSubtitle(unsigned int index) {
    if (count < index)
        return 0;
    return &subtitles[index];
}

AV_SUBTITLE *AV_SUBTITLE_ARRAY::FindSubtitle(unsigned int frame) {
    if (!count)
        return 0;
    AV_SUBTITLE *entries = subtitles;
    int low = -1, high = count;
    while (high - low > 1) {
        int mid = (high + low) / 2;
        if (frame <= entries[mid].frameNumber)
            high = mid;
        else
            low = mid;
    }
    int index = high - 1;
    if (index < 0)
        index = 0;
    int last = (int)count - 1;
    if (last > index)
        last = index;
    return &entries[last];
}

unsigned int AV_SUBTITLE_ARRAY::GetNumberOfSubtitle() { return count; }
}

static void SkipWhiteSpace(char **input, unsigned int *size) {
    char *s = *input;
    unsigned int i = 0;
    while (i < *size && isspace(s[i]))
        ++i;
    *input = s + i;
    *size -= i;
}

static int MyStrCmpi(const char *a, const char *b) {
    int difference = 0;
    unsigned int i;
    for (i = 0; a[i] && b[i]; ++i) {
        difference += tolower(a[i]) - tolower(b[i]);
        if (difference)
            return difference;
    }
    return a[i] - b[i];
}

static int FindJust(char *input, unsigned int size) {
    char saved = '\t';
    unsigned int i;
    for (i = 0; i < size; ++i) {
        if (input[i] == '\t' || input[i] == '\r') {
            saved = input[i];
            input[i] = 0;
            break;
        }
    }
    const char *names[] = {"RIGHT", "TOP", "CENTER", "LEFT", "BOTTOM"};
    int values[] = {0, 1, 2, 3, 4};
    int result = -1;
    for (unsigned int j = 0; j < 5; ++j) {
        if (!MyStrCmpi(names[j], input)) {
            result = values[j];
            break;
        }
    }
    if (i != size)
        input[i] = saved;
    return result;
}

static bool ReadNumber(char **input, unsigned int *size, int *out) {
    unsigned int i;
    char saved = '\t';
    for (i = 0; i < *size; ++i) {
        if ((*input)[i] == '\t' || (*input)[i] == '\n') {
            saved = (*input)[i];
            (*input)[i] = 0;
            break;
        }
    }
    char *end;
    int value = strtol(*input, &end, 10);
    *size -= end - *input;
    // This compares with the remaining size after strtol.
    if (i != *size)
        (*input)[i] = saved;
    if (end == *input)
        return false;
    *out = value;
    return true;
}

static void FindFirstCommand(char **input, unsigned int *size, char **commands,
                             unsigned int *lengths, unsigned int count, unsigned int *command) {
    char *s = *input;
    unsigned int j = 0;
    if (!s) {
        *input = 0;
        *size = 0;
        *command = -1;
        return;
    }
    SkipWhiteSpace(&s, size);
    for (unsigned int i = 0; i < *size; ++i) {
        for (j = 0; j < count; ++j) {
            unsigned int k;
            for (k = 0; k < lengths[j] && i + k < *size && commands[j][k] == s[i + k]; ++k) {}
            if (k == lengths[j]) {
                *input = s + (i + k);
                *size -= i + k;
                *command = j;
                return;
            }
        }
    }
    *input = 0;
    *size = 0;
    *command = -1;
}

namespace RCMP {
void AV_SUBTITLE_ARRAY::Init(void *buffer, unsigned int size) {
    char *data = (char *)buffer;
    int headerRow = -1;
    int lines = 0;
    int frameNumberColumn = -1;
    int strIDColumn = -1;
    int widthColumn = -1;
    int heightColumn = -1;
    int justifyXColumn = -1;
    int justifyYColumn = -1;
    int shapeIndexColumn = -1;
    int posXColumn = -1;
    int posYColumn = -1;
    int aColumn = -1;
    int rColumn = -1;
    int gColumn = -1;
    int bColumn = -1;
    char *commands[] = {
        "FRAME", "STRINGID", "X", "Y", "WIDTH", "HEIGHT", "JUSTIFY_X",
        "JUSTIFY_Y", "SHAPE", "A", "R", "G", "B"
    };
    unsigned int lengths[13];
    unsigned int i;
    for (i = 0; i < 13; ++i)
        lengths[i] = strlen(commands[i]);

    int first = 1;
    char saved = 0;
    unsigned int command;
    for (i = 0; i < size;) {
        if (data[i] == '\t' || first == 1) {
            first = 0;
            if (headerRow == -1) {
                char *input;
                unsigned int left = size - i;
                input = data + i;
                FindFirstCommand(&input, &left, commands, lengths, 13, &command);
                if (command != -1)
                    headerRow = lines;
            }
        }
        // Keep the two advances separate for the original loop comparison order.
        if (data[i] != '\n') {
            ++i;
            continue;
        }
        ++lines;
        first = 1;
        ++i;
    }
    if (headerRow == -1) {
        subtitles = 0;
        count = 0;
        return;
    }
    // The original counts newline-terminated rows after the header.
    lines = lines - headerRow - 1;
    subtitles = new AV_SUBTITLE[lines];
    count = lines;

    int column = 0;
    int row = 0;
    for (i = 0; i < size; ++i) {
        if (data[i] == '\n')
            ++row;
        if (headerRow == row)
            break;
    }
    first = 1;
    for (; i < size; ++i) {
        if (data[i] == '\t' || first == 1) {
            char *input;
            unsigned int left = size - i;
            input = data + i;
            FindFirstCommand(&input, &left, commands, lengths, 13, &command);
            first = 0;
            switch (command) {
            case 0: frameNumberColumn = column; break;
            case 1: strIDColumn = column; break;
            case 2: posXColumn = column; break;
            case 3: posYColumn = column; break;
            case 4: widthColumn = column; break;
            case 5: heightColumn = column; break;
            case 6: justifyXColumn = column; break;
            case 7: justifyYColumn = column; break;
            case 8: shapeIndexColumn = column; break;
            case 9: aColumn = column; break;
            case 10: rColumn = column; break;
            case 11: gColumn = column; break;
            case 12: bColumn = column; break;
            }
            ++column;
        }
        if (data[i] == '\n') {
            first = 1;
            ++i;
            break;
        }
    }
    // Each newline carries the previous row forward as defaults.
    column = 0;
    row = 0;
    while (i < size) {
        if (data[i] == '\t' || first == 1) {
            if (first != 1)
                ++i;
            unsigned int length = 0;
            for (; i + length < size; ++length) {
                if (data[i + length] == '\t' || data[i + length] == '\n')
                    break;
            }
            if (i + length != size) {
                saved = data[i + length];
                data[i + length] = 0;
            }
            first = 0;
            if (column == frameNumberColumn) {
                char *input;
                unsigned int left = size - i;
                input = data + i;
                int value = subtitles[row - 1 > 0 ? row - 1 : 0].frameNumber;
                ReadNumber(&input, &left, &value);
                subtitles[row].SetFrameNumber(value);
            } else if (column == strIDColumn) {
                char *input;
                unsigned int left = size - i;
                input = data + i;
                int value = subtitles[row - 1 > 0 ? row - 1 : 0].strID;
                ReadNumber(&input, &left, &value);
                subtitles[row].SetStrID(value);
            } else if (column == widthColumn) {
                char *input;
                unsigned int left = size - i;
                input = data + i;
                int value = subtitles[row - 1 > 0 ? row - 1 : 0].width;
                ReadNumber(&input, &left, &value);
                subtitles[row].SetWidth(value);
            } else if (column == heightColumn) {
                char *input;
                unsigned int left = size - i;
                input = data + i;
                int value = subtitles[row - 1 > 0 ? row - 1 : 0].height;
                ReadNumber(&input, &left, &value);
                subtitles[row].SetHeight(value);
            } else if (column == justifyXColumn) {
                int value = FindJust(data + i, size - i);
                if (value != -1)
                    subtitles[row].SetJustifyX((AV_SUBTITLE::JUSTIFY_ENUM)value);
                else
                    subtitles[row].SetJustifyX(subtitles[row - 1 > 0 ? row - 1 : 0].justifyX);
            } else if (column == justifyYColumn) {
                int value = FindJust(data + i, size - i);
                if (value != -1)
                    subtitles[row].SetJustifyY((AV_SUBTITLE::JUSTIFY_ENUM)value);
                else
                    subtitles[row].SetJustifyY(subtitles[row - 1 > 0 ? row - 1 : 0].justifyY);
            } else if (column == shapeIndexColumn) {
                char *input;
                unsigned int left = size - i;
                input = data + i;
                int value = subtitles[row - 1 > 0 ? row - 1 : 0].shapeIndex;
                ReadNumber(&input, &left, &value);
                subtitles[row].SetShapeIndex(value);
            } else if (column == posXColumn) {
                char *input;
                unsigned int left = size - i;
                input = data + i;
                int value = subtitles[row - 1 > 0 ? row - 1 : 0].posX;
                ReadNumber(&input, &left, &value);
                subtitles[row].SetPosX(value);
            } else if (column == posYColumn) {
                char *input;
                unsigned int left = size - i;
                input = data + i;
                int value = subtitles[row - 1 > 0 ? row - 1 : 0].posY;
                ReadNumber(&input, &left, &value);
                subtitles[row].SetPosY(value);
            } else if (column == aColumn) {
                char *input;
                unsigned int left = size - i;
                input = data + i;
                int value = subtitles[row - 1 > 0 ? row - 1 : 0].a;
                ReadNumber(&input, &left, &value);
                subtitles[row].SetA(value);
            } else if (column == rColumn) {
                char *input;
                unsigned int left = size - i;
                input = data + i;
                int value = subtitles[row - 1 > 0 ? row - 1 : 0].r;
                ReadNumber(&input, &left, &value);
                subtitles[row].SetR(value);
            } else if (column == gColumn) {
                char *input;
                unsigned int left = size - i;
                input = data + i;
                int value = subtitles[row - 1 > 0 ? row - 1 : 0].g;
                ReadNumber(&input, &left, &value);
                subtitles[row].SetG(value);
            } else if (column == bColumn) {
                char *input;
                unsigned int left = size - i;
                input = data + i;
                int value = subtitles[row - 1 > 0 ? row - 1 : 0].b;
                ReadNumber(&input, &left, &value);
                subtitles[row].SetB(value);
            }
            ++column;
            if (i + length != size)
                data[i + length] = saved;
        } else {
            if (data[i] == '\n') {
                ++row;
                column = 0;
                first = 1;
                subtitles[row < count - 1 ? row : count - 1] = subtitles[row - 1];
            }
            ++i;
        }
    }
}

AV_SUBTITLE::AV_SUBTITLE() {
    strID = 0xffffffff;
    a = 255;
    posX = 32;
    posY = 350;
    width = 600;
    height = 50;
    r = 255;
    g = 255;
    frameNumber = 0xffffffff;
    b = 255;
    justifyX = (JUSTIFY_ENUM)2;
    shapeIndex = 0;
    texture = 0;
    source = 0;
    justifyY = (JUSTIFY_ENUM)2;
    wrapped = 0;
}

void AV_SUBTITLE::SetPosX(int value) { posX = value; }
void AV_SUBTITLE::SetPosY(int value) { posY = value; }
void AV_SUBTITLE::SetWidth(unsigned int value) { width = value; }
void AV_SUBTITLE::SetHeight(unsigned int value) { height = value; }
void AV_SUBTITLE::SetStrID(unsigned int value) { strID = value; }
void AV_SUBTITLE::SetFrameNumber(unsigned int value) { frameNumber = value; }
void AV_SUBTITLE::SetJustifyX(JUSTIFY_ENUM value) { justifyX = value; }
void AV_SUBTITLE::SetJustifyY(JUSTIFY_ENUM value) { justifyY = value; }
void AV_SUBTITLE::SetShapeIndex(unsigned int value) { shapeIndex = value; }
void AV_SUBTITLE::SetA(unsigned int value) { a = value; }
void AV_SUBTITLE::SetR(unsigned int value) { r = value; }
void AV_SUBTITLE::SetG(unsigned int value) { g = value; }
void AV_SUBTITLE::SetB(unsigned int value) { b = value; }
}
