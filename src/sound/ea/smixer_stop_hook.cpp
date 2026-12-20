// AI-assisted GR8E69 reconstruction. See docs/research/ea-audio-service.md.
struct MixerCallbacks {
    char unknown[8];
    void (*release)(int);
};

extern "C" MixerCallbacks sndmix;
extern "C" void MIX_stop(int);

void MIXI_stop(int index) {
    MIX_stop(index);
    sndmix.release(index);
}
