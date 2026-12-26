#ifndef GAME_DRAW_COMMAND_H
#define GAME_DRAW_COMMAND_H
// One queued draw of a CDrawContext: the bins run their commands in key order, calling execute with the address of the
// parameters. The class name is original; the member names are inferred.
class CDrawContext;
enum ERenderBins { RenderBinUnknown = 0 };
struct DrawCommand {
    unsigned int sortKey;
    unsigned int secondKey; // +0x04, decides between equal keys
    unsigned int unknown_08;
    void *parameters[4]; // +0x0c, handed to the execute function
    void (*execute)(CDrawContext &, void **);
    bool operator<(const DrawCommand &other) const {
        if (sortKey < other.sortKey)
            return true;
        if (sortKey > other.sortKey)
            return false;
        return secondKey < other.secondKey;
    }
};
typedef char DrawCommandStorageCheck[sizeof(DrawCommand) == 32 ? 1 : -1];
#endif
