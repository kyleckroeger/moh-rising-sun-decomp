// The sound library's random generator (srandom.c). SNDI_randomseed adds a value to each of the six original seed
// words, and iSNDrandom steps the state.
// Adapted from the Frontline decompilation's src/ea/srandom.c (CC0); see docs/research/frontline-audio.md.

unsigned int SNDIrandseedorig[6] = {0xf22d0e56, 0x883126e9, 0xc624dd2f, 0x702c49c, 0x9e353f7d, 0x6fdf3b64};
unsigned int SNDIrandseed[6];

void SNDI_randomseed(unsigned int seed) {
    int i;

    for (i = 0; i < 6; i++)
        SNDIrandseed[i] = SNDIrandseedorig[i] + seed;
}

// Propagate carries through the remaining words. Only the first pair
// tests the sum against both operands.
int iSNDrandom() {
    unsigned int result = SNDIrandseed[5] + SNDIrandseed[4];
    unsigned int carry = 0;
    if (result < SNDIrandseed[5] || result < SNDIrandseed[4])
        carry = 1;
    SNDIrandseed[4] = result;
    result = result + SNDIrandseed[3] + carry;
    carry = result < SNDIrandseed[3];
    SNDIrandseed[3] = result;
    result = result + SNDIrandseed[2] + carry;
    carry = result < SNDIrandseed[2];
    SNDIrandseed[2] = result;
    result = result + SNDIrandseed[1] + carry;
    carry = result < SNDIrandseed[1];
    SNDIrandseed[1] = result;
    result = result + SNDIrandseed[0] + carry;
    SNDIrandseed[0] = result;
    if (++SNDIrandseed[5] == 0 && ++SNDIrandseed[4] == 0 && ++SNDIrandseed[3] == 0 &&
        ++SNDIrandseed[2] == 0 && ++SNDIrandseed[1] == 0) {
        ++SNDIrandseed[0];
        ++result;
    }
    return result;
}
