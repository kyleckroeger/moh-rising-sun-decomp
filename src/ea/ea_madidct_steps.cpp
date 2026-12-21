// AI-assisted GR8E69 reconstruction. See docs/Loading.md.
#if defined(DECOMP_COMPARE)
extern "C" int fixedmult(int, int);

static inline void Transform8(const int *in, int *out, int stride) {
    int diff53 = in[5] - in[3];
    int sum53 = in[5] + in[3];
    int diff17 = in[1] - in[7];
    int sum17 = in[1] + in[7];
    int cross = sum17 - sum53;
    sum53 += sum17;
    sum17 = fixedmult(diff53 + diff17, 25080);
    diff53 = fixedmult(diff53, 35468) + sum17;
    cross = fixedmult(cross, 46341);
    diff17 = fixedmult(diff17, 85627) - sum17;
    int odd0 = sum53 + diff17;
    int odd1 = diff17 + cross;
    cross += diff53;

    int sum04 = in[0] + in[4];
    int diff04 = in[0] - in[4];
    int diff26 = fixedmult(in[2] - in[6], 46341);
    int sum26 = in[2] + in[6] + diff26;
    int even3 = sum04 - sum26;
    sum04 += sum26;
    int even2 = diff04 - diff26;
    diff04 += diff26;

    out[0] = sum04 + odd0;
    out[stride] = diff04 + odd1;
    out[2 * stride] = even2 + cross;
    out[3 * stride] = even3 + diff53;
    out[4 * stride] = even3 - diff53;
    out[5 * stride] = even2 - cross;
    out[6 * stride] = diff04 - odd1;
    out[7 * stride] = sum04 - odd0;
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
#endif
