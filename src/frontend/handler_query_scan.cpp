// AI-assisted GR8E69 reconstruction. See docs/research/handler-movies.md.
#include "ShellManager.h"
#include "QuickMemcardScan.h"
#include "Shell.h"

void QuickMemcardScan::Execute(const char *, unsigned int) {
    g_Shell.profilesFound = 1;
}
