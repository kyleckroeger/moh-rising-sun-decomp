// EA's MAD inverse transform (madidct.cpp). Function and table names come from the symbol table; parameter and local names
// are inferred. A fast 8-point transform on 16.16 fixed point: it runs each column and then each row.
// AI-assisted GR8E69 reconstruction. See docs/Loading.md.
extern "C" int fixedmult(int, int);

static inline void Transform8(const int *in, int *out, int stride) {
    int diff53 = in[5] - in[3];
    int sum53 = in[5] + in[3];
    int sum17 = in[1] + in[7];
    int diff17 = in[1] - in[7];
    int cross = sum17 - sum53;
    sum53 += sum17;
    sum17 = fixedmult(diff53 + diff17, 25080);
    diff53 = fixedmult(diff53, 35468) + sum17;
    cross = fixedmult(cross, 46341);
    diff17 = fixedmult(diff17, 85627) - sum17;
    sum53 += diff17;
    diff17 += cross;
    cross += diff53;

    int sum04 = in[0] + in[4];
    int diff04 = in[0] - in[4];
    int diff26 = fixedmult(in[2] - in[6], 46341);
    int sum26 = in[2] + in[6] + diff26;
    // Reuse the two sums for the differences in the even half.
    sum17 = sum04 - sum26;
    sum04 += sum26;
    sum26 = diff04 - diff26;
    diff04 += diff26;

    out[0] = sum04 + sum53;
    out[stride] = diff04 + diff17;
    out[2 * stride] = sum26 + cross;
    out[3 * stride] = sum17 + diff53;
    out[4 * stride] = sum17 - diff53;
    out[5 * stride] = sum26 - cross;
    out[6 * stride] = diff04 - diff17;
    out[7 * stride] = sum04 - sum53;
}

extern "C" {
static void IdctColumn(const int *in, int *out) {
    if (!(in[1] | in[2] | in[3] | in[4] | in[5] | in[6] | in[7])) {
        out[0] = in[0];
        out[8] = in[0];
        out[16] = in[0];
        out[24] = in[0];
        out[32] = in[0];
        out[40] = in[0];
        out[48] = in[0];
        out[56] = in[0];
        return;
    }
    Transform8(in, out, 8);
}

static void IdctRow(const int *in, int *out) {
    Transform8(in, out, 1);
}
}

int idctinput[64];
static int work[64];

extern "C" void idctcompute(int *out, int stride) {
    IdctColumn(idctinput, work);
    IdctColumn(idctinput + 8, work + 1);
    IdctColumn(idctinput + 16, work + 2);
    IdctColumn(idctinput + 24, work + 3);
    IdctColumn(idctinput + 32, work + 4);
    IdctColumn(idctinput + 40, work + 5);
    IdctColumn(idctinput + 48, work + 6);
    IdctColumn(idctinput + 56, work + 7);
    IdctRow(work, out);
    IdctRow(work + 8, out + stride);
    IdctRow(work + 16, out + stride * 2);
    IdctRow(work + 24, out + stride * 3);
    IdctRow(work + 32, out + stride * 4);
    IdctRow(work + 40, out + stride * 5);
    IdctRow(work + 48, out + stride * 6);
    IdctRow(work + 56, out + stride * 7);
}
