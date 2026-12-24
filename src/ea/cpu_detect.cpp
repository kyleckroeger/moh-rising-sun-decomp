// AI-assisted target-specific CPU description; see docs/research/card-interface-lifecycle.md.
extern "C" char *strcpy(char *, const char *);

struct CPUInfoView {
    unsigned long long clock;
    char name[16];
};

extern CPUInfoView cpuinfo;

#ifdef DECOMP_COMPARE
unsigned int coreClock __attribute__((address(0x800000fc)));

extern "C" void CPU_detect() {
    unsigned int rate = coreClock;
    cpuinfo.clock = rate;
    strcpy(cpuinfo.name, "Gekko PowerPC");
}
#endif
