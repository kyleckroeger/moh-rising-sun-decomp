// Adapted from Frontline src/ea/srandom.c (CC0) with Codex. See docs/research/frontline-audio.md.
extern unsigned int SNDIrandseed[6];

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
