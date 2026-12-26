// Big-file headers (locatbig.cpp): BIG_stricmp compares names without case; BIG_typeofheader recognises a header from its
// big-endian first bytes (0xc0fb, "BIGF" or "BIG" plus any fourth byte) and BIG_sizeofheader reads its big-endian size;
// BIG_debuginfo reads an archive's debug block; BIG_locateentryz finds an entry by name or by index, returning its name
// with its offset and size fields read big-endian from the entry record, or null with both cleared. The offset field is
// read as a 64-bit value whose high part (fields wider than 4 bytes) is discarded when it is stored. BIG_locateoffset and
// BIG_locateoffsetz fetch an entry's offset by name, BIG_locate and BIG_locatez turn that into an address, and BIG_count
// reads the entry count. The functions are named by the symbols; the parameter names, header layouts and entry layout are
// inferred.
extern "C" {
unsigned int strlen(const char*);
extern const char _ctype_[];
}

static int BIG_stricmp(const char* a, const char* b) {
    int ca = *a;
    int la = ca;
    int lb;
    int diff;

    if ((_ctype_ + 1)[ca] & 1)
        la = ca + 32;
    lb = *b;
    if ((_ctype_ + 1)[lb] & 1)
        lb += 32;
    diff = la - lb;
    if (!diff && ca) {
        int cb;
        do {
            cb = *++a;
            b++;
            int lc = cb;
            if ((_ctype_ + 1)[cb] & 1)
                lc = cb + 32;
            int ld = *b;
            if ((_ctype_ + 1)[ld] & 1)
                ld += 32;
            diff = lc - ld;
        } while (!diff && cb);
    }
    return diff;
}

extern "C" int BIG_typeofheader(void* header) {
    const unsigned char* p = (const unsigned char*)header;
    int type = 0;

    if ((p[0] << 8 | p[1]) == 0xc0fb) {
        type = 1;
    } else {
        int magic = p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];

        if (magic == 0x42494746)
            type = 2;
        else if ((magic & ~0xff) == 0x42494700)
            type = 3;
    }
    return type;
}

extern "C" int BIG_sizeofheader(void* header) {
    const unsigned char* p = (const unsigned char*)header;
    int size = 0;

    switch (BIG_typeofheader(header)) {
    case 1:
        size = (p[2] << 8 | p[3]) + 4;
        break;
    case 2:
    case 3:
        {
            const unsigned char* q = p + 12;

            size = q[0] << 24 | q[1] << 16 | q[2] << 8 | q[3];
        }
        break;
    }
    return size;
}

static int BIG_debuginfo(const void* header, int* version, unsigned int* value) {
    int result = 0;
    const unsigned char* end = (const unsigned char*)header + BIG_sizeofheader((void*)header);
    const char* tag = (const char*)end - 8;

    if (((unsigned char)(tag[0] - 'A') <= 25 || (unsigned char)(tag[0] - 'a') <= 25) && (unsigned char)(tag[1] - '0') <= 9 &&
        (unsigned char)(tag[2] - '0') <= 9 && (unsigned char)(tag[3] - '0') <= 9) {
        result = 8;
        if (version)
            *version = (tag[1] - '0') * 100 + (tag[2] - '0') * 10 + (tag[3] - '0');
        if (value) {
            const unsigned char* p = end - 4;

            *value = p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
        }
    }
    return result;
}

static inline unsigned int BIG_getsmall(const unsigned char* p, int bytes) {
    unsigned int value;

    if (bytes == 1)
        value = p[0];
    else if (bytes == 2)
        value = p[0] << 8 | p[1];
    else if (bytes == 3)
        value = p[0] << 16 | p[1] << 8 | p[2];
    else if (bytes == 4)
        value = p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
    else
        value = 0;
    return value;
}

static inline unsigned long long BIG_getnum(const unsigned char* p, int bytes) {
    if (bytes <= 4)
        return BIG_getsmall(p, bytes);
    return (unsigned long long)BIG_getsmall(p, bytes - 4) << 32 | BIG_getsmall(p + bytes - 4, 4);
}

extern "C" void* BIG_locateentryz(void* header, const char* name, int index, int* offset, int* size) {
    int count = 0;
    int debug = BIG_debuginfo(header, 0, 0);
    const unsigned char* entry = (const unsigned char*)header + 16;
    int offsetBytes = 4;
    int sizeBytes = 4;
    const unsigned char* end = (const unsigned char*)header + BIG_sizeofheader(header) - debug;

    switch (BIG_typeofheader(header)) {
    case 2:
        break;
    case 3:
        offsetBytes = ((const char*)header)[3] - '0';
        sizeBytes = offsetBytes;
        if (sizeBytes > 4)
            sizeBytes = 4;
        break;
    case 1:
        entry = (const unsigned char*)header + 6;
        offsetBytes = 3;
        sizeBytes = 3;
        break;
    }

    if (name) {
        while (entry < end) {
            const char* entryName = (const char*)entry + offsetBytes + sizeBytes;
            if (!BIG_stricmp(entryName, name)) {
                if (offset)
                    *offset = BIG_getnum(entry, offsetBytes);
                if (size)
                    *size = BIG_getsmall(entry + offsetBytes, sizeBytes);
                return (void*)entryName;
            }
            entry = (const unsigned char*)entryName + strlen(entryName) + 1;
        }
    } else {
        while (entry < end) {
            const char* entryName = (const char*)entry + offsetBytes + sizeBytes;
            if (count == index) {
                if (offset)
                    *offset = BIG_getnum(entry, offsetBytes);
                if (size)
                    *size = BIG_getsmall(entry + offsetBytes, sizeBytes);
                return (void*)entryName;
            }
            count++;
            entry = (const unsigned char*)entryName + strlen(entryName) + 1;
        }
    }
    if (offset)
        *offset = 0;
    if (size)
        *size = 0;
    return 0;
}

extern "C" {
void* BIG_locateentry(void* header, const char* name, int index, int* offset, int* size) {
    return BIG_locateentryz(header, name, index, offset, size);
}

unsigned int BIG_locateoffset(void* header, const char* name) {
    int offset = 0;

    if (name)
        BIG_locateentry(header, name, 0, &offset, 0);
    return offset;
}

unsigned int BIG_locateoffsetz(void* header, const char* name) {
    int offset = 0;

    if (name)
        BIG_locateentryz(header, name, 0, &offset, 0);
    return offset;
}

void* BIG_locate(void* header, const char* name) {
    void* data = 0;
    int offset = BIG_locateoffset(header, name);

    if (offset)
        data = (char*)header + offset;
    return data;
}

void* BIG_locatez(void* header, const char* name) {
    void* data = 0;
    int offset = BIG_locateoffsetz(header, name);

    if (offset)
        data = (char*)header + offset;
    return data;
}

int BIG_count(void* header) {
    const unsigned char* p = (const unsigned char*)header;
    int count = 0;

    switch (BIG_typeofheader(header)) {
    case 1:
        count = p[4] << 8 | p[5];
        break;
    case 2:
    case 3:
        {
            const unsigned char* q = p + 8;

            count = q[0] << 24 | q[1] << 16 | q[2] << 8 | q[3];
        }
        break;
    }
    return count;
}
}
