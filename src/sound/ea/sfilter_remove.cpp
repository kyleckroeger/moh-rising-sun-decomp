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

    if (filter == prev) {
        *list = prev->in[0];
        return;
    }
    cur = prev->in[0];
    if (!cur)
        return;
    if (cur != filter) {
        do {
            prev = cur;
            if (!prev->in[0])
                return;
            cur = prev->in[0];
        } while (cur != filter);
    }
    if (!cur)
        return;
    if (cur == filter) {
        if (cur->in[0])
            cur->in[0]->out[0] = prev;
        prev->in[0] = prev->in[0]->in[0];
    }
}
#endif
