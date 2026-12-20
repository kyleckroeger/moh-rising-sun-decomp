// AI-assisted GR8E69 reconstruction. See docs/research/ea-audio-service.md.
struct Filter {
    void* process;
    void (*release)(Filter*);
    Filter* in[2];
    Filter* out[2];
    unsigned short priority;
    unsigned char connected;
};

struct SNDFILTERDEF {
    void* args;
    int size;
    short unknown;
    unsigned short priority;
    void (*init)(Filter*, void*, int);
    void* process;
    void (*release)(Filter*);
};

struct MixChannel {
    char unknown[64];
    Filter* filters;
    char unknown44[28];
};

struct MixState {
    char unknown[472];
    MixChannel* channels;
};

extern "C" MixState sndmix;
extern "C" void SFILTER_add(Filter**, Filter*);
void* SNDMEMI_allocz(int);

extern "C" void MIX_filteradd(int index, int channelIndex, SNDFILTERDEF* spec) {
    MixChannel* channel = &sndmix.channels[index];
    Filter* filter = (Filter*)SNDMEMI_allocz(spec->size);
    spec->init(filter, spec->args, channelIndex);
    filter->priority = spec->priority;
    filter->process = spec->process;
    filter->release = spec->release;
    filter->connected = 0;
    SFILTER_add(&channel->filters, filter);
}
