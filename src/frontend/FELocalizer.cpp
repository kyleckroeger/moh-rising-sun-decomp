// AI-assisted GR8E69 reconstruction; private FELocalizer.cpp helper.
// See docs/research/feng-packages.md.
// AI-assisted GR8E69 reconstruction; private FELocalizer.cpp helpers.
// Inferred inline: the digit test sees the character widened by the call.
// FELocalizer: string tables keyed by label hash; see docs/Frontend.md.
// AI-assisted GR8E69 reconstruction; see docs/research/feng-lifecycle.md.
// FELocalizer: escaping characters outside the printable range as \\NNN\\.
// FELocalizer: reading the next line that holds a printable character.
#include "FEngStrings.h"
#include <string.h>
#include "FELocalizer.h"
#include "FEHash.h"

static void FECopyString(char *&out, const char *text) {
    if (out) delete[] out;
    out = 0;
    if (text) {
        out = new ("source/FEngine/FELocalizer.cpp:25") char[strlen(text) + 1];
        strcpy(out, text);
    }
}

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

// A private helper of FELocalizer.cpp, defined earlier in the original file.
void FECopyString(char *&, const char *);

void FELocalString::SetLabelName(const char *name) {
    FECopyString(label, name);
    hash = FEHashUpper(label);
}
void FELocalString::SetPlatform(const char *text) { FECopyString(platform, text); }
void FELocalString::SetComment(const char *text) { FECopyString(comment, text); }
void FELocalString::SetFlags(const char *text) { FECopyString(flags, text); }
void FELocalString::SetSize(const char *) {}

FELocalizer::FELocalizer() : numLanguages(0), storeLabels(1) {
    numStrings = 0;
    capacity = 0;
    unknown_20 = 0;
    entries = 0;
}
FELocalizer::~FELocalizer() { ReleaseAll(); }
void FELocalizer::ReleaseAll() {
    delete[] entries;
    storeLabels = 1;
    entries = 0;
    numLanguages = 0;
    capacity = 0;
    numStrings = 0;
    unknown_20 = 0;
}
void FELocalizer::SetNumLanguages(unsigned long count) {
    numLanguages = count;
    for (unsigned long i = 0; i < numLanguages; i++) languages.AddTail(new ("source/FEngine/FELocalizer.cpp:134") FENode);
}
void FELocalizer::SetLanguageName(const char *name, unsigned long index) {
    ((FENode *)languages.FEMinList::FindNode(index))->SetName(name);
}
void FELocalizer::AllocStrings(unsigned long count) {
    if (count == 0) {
        delete[] entries;
        entries = 0;
        numStrings = 0;
        capacity = 0;
    } else {
        FELocalString *grown = new ("source/FEngine/FELocalizer.cpp:180") FELocalString[count];
        unsigned long keep = count;
        if (keep > numStrings) keep = numStrings;
        void *dest = grown;
        memcpy(dest, entries, keep * sizeof(FELocalString));
        memset(entries, 0, keep * sizeof(FELocalString));
        delete[] entries;
        entries = grown;
        capacity = count;
        numStrings = keep;
    }
    unknown_20 = 0;
}
FEWideString *FELocalizer::GetString(const char *label, unsigned long language) const {
    return GetString(FEHashUpper(label), language);
}
FEWideString *FELocalizer::GetString(unsigned long hash, unsigned long language) const {
    int index = GetLabelIndex(hash);
    if (index == -1) return 0;
    return &entries[index].strings[language];
}
int FELocalizer::GetLabelIndex(const char *label) const { return GetLabelIndex(FEHashUpper(label)); }
int FELocalizer::GetLabelIndex(unsigned long hash) const {
    for (unsigned long i = 0; i < numStrings; i++) {
        if (entries[i].hash == hash) return i;
    }
    return -1;
}
void FELocalizer::SetString(const char *label, unsigned long language, FEWideString &text) {
    unsigned long hash = FEHashUpper(label);
    if (!SetString(hash, language, text)) {
        if (numStrings == capacity) AllocStrings(numStrings + 64);
        entries[numStrings].strings = new ("source/FEngine/FELocalizer.cpp:274") FEWideString[numLanguages];
        entries[numStrings].strings[language] = text;
        if (storeLabels) entries[numStrings].SetLabelName(label);
        entries[numStrings].hash = hash;
        unknown_20 = 0;
        numStrings++;
    }
}
int FELocalizer::SetString(unsigned long hash, unsigned long language, FEWideString &text) {
    int index = GetLabelIndex(hash);
    if (index == -1) return 0;
    entries[index].strings[language] = text;
    return 1;
}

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

int CompareUpper(const short *, const char *);
int CompareUpperSubst(const short *, const char *);
int WideToCharString(char *, const short *);
int AtoI(const char *);
// Inferred helper.
static inline FENode *Head(const FEMinList &l) { return (FENode *)l.head; }
int FELocalizer::ReadLocaleData(void *buffer, unsigned long size) {
    short wide[2048]; char text[2048], label[256];
    unsigned long offset = 0;
    int index = 0;
    FEWideString value;
    char *data = (char *)buffer;
    if (!ReadNextString(wide, data, offset, size)) return 0;
    if (CompareUpper(wide, "[HEADER]")) return 0;
    int read;
    do {
        read = ReadNextString(wide, data, offset, size);
    } while (read && CompareUpperSubst(wide, "Languages"));
    if (!read) return 0;
    unsigned long i = 9;
    WideToCharString(text, wide);
    while (text[i] && (unsigned long)(text[i] - '0') > 9) ++i;
    SetNumLanguages(AtoI(text + i));
    for (i = 0; i < numLanguages; ++i)
        if (ReadNextString(wide, data, offset, size) && WideToCharString(text, wide)) SetLanguageName(text, i);
    int more;
    do {
        wide[0] = 0;
        more = ReadNextString(wide, data, offset, size);
        if (!wide[0]) continue;
        if (!CompareUpperSubst(wide, "[LABEL]")) {
            WideToEscapeString(label, wide + 8);
            value = (const char *)0;
            SetString(label, 0, value);
            index = GetLabelIndex(label);
        } else if (!CompareUpperSubst(wide, "[PLATFORM]")) {
            WideToEscapeString(text, wide + 11); entries[index].SetPlatform(text);
        } else if (!CompareUpperSubst(wide, "[COMMENT]")) {
            WideToEscapeString(text, wide + 10); entries[index].SetComment(text);
        } else if (!CompareUpperSubst(wide, "[FLAGS]")) {
            WideToEscapeString(text, wide + 8); entries[index].SetFlags(text);
        } else if (!CompareUpperSubst(wide, "[MAX_SIZE]")) {
            WideToEscapeString(text, wide + 11); entries[index].SetSize(text);
        } else {
            FENode *node = Head(languages);
            unsigned long language = 0;
            while (node && CompareUpperSubst(wide + 1, node->name)) {
                node = (FENode *)node->next;
                ++language;
            }
            if (node) {
                value = wide + strlen(node->name) + 3;
                entries[index].strings[language] = value;
            }
        }
    } while (more);
    return 1;
}

// A private helper of FELocalizer.cpp, defined earlier in the original file.
char *ItoA(char *, unsigned long);

void FELocalizer::WideToEscapeString(char *out, const short *in) {
    if (!in) {
        *out = 0;
        return;
    }
    while (*in) {
        if ((unsigned short)*in >= 31 && (unsigned short)*in <= 127) {
            *out++ = *in++;
        } else {
            *out++ = '\\';
            out = ItoA(out, *in++);
            *out++ = '\\';
        }
    }
    *out = 0;
}

// AI-assisted GR8E69 reconstruction. See docs/research/feng-packages.md.
struct LocaleInputByte {
    unsigned char byte;

    char Character() const { return (char)byte; }
    bool IsDigit() const { return byte >= '0' && byte <= '9'; }
    int Digit() const { return Character() - '0'; }
};

int FELocalizer::ReadString(short *out, char *data, unsigned long &offset, unsigned long size) {
    bool escaped = false;
    short value = 0;
    unsigned long i;
    for (i = offset; i < size; ++i) {
        LocaleInputByte input = { (unsigned char)data[i] };
        if (input.Character() == '\r' || input.Character() == '\n') break;
        if (escaped) {
            if (input.byte == '\\') {
                *out++ = value;
                escaped = false;
            } else if (input.IsDigit()) {
                int digit = input.Digit();
                value = value * 10 + digit;
            }
        } else if (data[i] == '\\') {
            char next;
            if (i + 1 < size && (next = data[i + 1]) == '\\') *out++ = next;
            else { escaped = true; value = 0; }
        } else *out++ = data[i];
    }
    *out = 0;
    while (i < size && (data[i] == '\r' || data[i] == '\n')) ++i;
    offset = i;
    return i < size;
}

int FELocalizer::ReadNextString(short *out, char *data, unsigned long &offset, unsigned long size) {
    int more;
    do {
        more = ReadString(out, data, offset, size);
        int i = 0;
        while (out[i] <= 31 && out[i]) i++;
        if (out[i]) break;
    } while (more == 1);
    return more;
}
