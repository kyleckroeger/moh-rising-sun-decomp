// AI-assisted GR8E69 reconstruction. See docs/Memory.md.
extern "C" {
unsigned long ARGetBaseAddress();
void VMInit(unsigned long, unsigned long, unsigned long);
int VMAlloc(unsigned long, unsigned long);
void VMSetPageReplacementPolicy(long);
}
extern unsigned long VMStartLoc;

void SetupVM() {
    const unsigned long halfAram = 8 * 1024 * 1024;
    unsigned long base = ARGetBaseAddress() + halfAram;
    unsigned long size = halfAram - ARGetBaseAddress();
    VMInit(256 * 1024, base, size);
    VMAlloc(VMStartLoc, size);
    VMSetPageReplacementPolicy(1);
}
