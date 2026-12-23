// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundEntryLists.h"
#include "DwiList.h"

SoundSchedule::SoundSchedule() : nextEventID(99) {}

void SoundSchedule::Init() {
    banks.reserve(150);
    streams.reserve(10);
    entries.reserve(160);
}

void SoundSchedule::Shutdown() {
    dwi::list<SoundEntry *>::iterator it(0);
    // The original walks the pointer list without calling the entries.
    for (it = entries.begin(); it != entries.end(); it++) {}
    dwi::ResetList(banks);
    dwi::ResetList(streams);
    dwi::ResetList(entries);
    busses.Shutdown();
}
