#include <string.h>
// AI-assisted target-specific CPU description; see docs/research/card-interface-lifecycle.md.

struct CPUInfoView {
    unsigned long long clock;
    char name[16];
};

extern CPUInfoView cpuinfo;

unsigned int coreClock __attribute__((address(0x800000fc)));

extern "C" unsigned int CPU_detect() {
    unsigned int rate = coreClock;
    cpuinfo.clock = rate;
    strcpy(cpuinfo.name, "Gekko PowerPC");
    return rate;
}
