// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
extern unsigned int g_curShot, g_shotsToSend;
extern unsigned int g_samplesPerPixel, g_curSamplesPerPixel;
extern int g_poissonNumSamples;
extern float g_pixelWidth;
struct SampleOffset { float x, y; };
extern SampleOffset *g_poissonDiscSamples;

static const float origin[] __attribute__((section(".rodata.origin"))) = {0.0f};

extern "C" {
double sqrt(double);

int ScreenshotIsActive() {
    return g_curShot < g_shotsToSend;
}

void GetScreenshotViewportOffsets(float *x, float *y) {
    *x = origin[0];
    *y = origin[0];
    if (g_shotsToSend > 1) {
        unsigned int width = (unsigned int)sqrt(g_shotsToSend);
        *x = (float)(g_curShot % width) / width;
        *y = -(float)(g_curShot / width) / width;
    }
    if (g_samplesPerPixel > 1) {
        unsigned int width = (unsigned int)sqrt(g_shotsToSend);
        float dx, dy;
        if (g_poissonNumSamples) {
            if (!(g_pixelWidth < 1.0f)) {
                dx = g_poissonDiscSamples[g_curSamplesPerPixel].x * g_pixelWidth - (g_pixelWidth - 1.0f) * 0.5f;
                dy = -g_poissonDiscSamples[g_curSamplesPerPixel].y * g_pixelWidth - (g_pixelWidth - 1.0f) * 0.5f;
            } else {
                dx = g_poissonDiscSamples[g_curSamplesPerPixel].x * g_pixelWidth;
                dy = -g_poissonDiscSamples[g_curSamplesPerPixel].y * g_pixelWidth;
            }
        } else {
            unsigned int samples = (unsigned int)sqrt(g_samplesPerPixel);
            dx = (float)(g_curSamplesPerPixel % samples) / samples;
            dy = -(float)(g_curSamplesPerPixel / samples) / samples;
        }
        *x += dx / width;
        *y += dy / width;
    }
}
}
