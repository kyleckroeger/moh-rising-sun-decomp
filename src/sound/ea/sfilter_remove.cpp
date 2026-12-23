// Adapted from Frontline src/ea/sfilter.c (CC0) with Codex. See docs/research/frontline-audio.md.
#if defined(DECOMP_COMPARE)
struct SFILTER {
    char field0[8];
    SFILTER* in[2];
    SFILTER* out[2];
    unsigned short priority;
    unsigned char connected;
};

extern "C" void SFILTER_remove(SFILTER** list, SFILTER* filter) {
    SFILTER* prev = *list;
    SFILTER* cur;
    SFILTER* next;

    if (filter == prev) {
        *list = prev->in[0];
        return;
    }

    cur = next = prev->in[0];
    if (!cur)
        return;
    if (next != filter) {
        do {
            prev = next;
            cur = prev->in[0];
            if (!cur)
                return;
            next = cur;
        } while (next != filter);
    }
    if (!next)
        return;
    if (cur == filter) {
        filter = filter->in[0];
        if (filter)
            filter->out[0] = prev;
        prev->in[0] = prev->in[0]->in[0];
    }
}
#endif
