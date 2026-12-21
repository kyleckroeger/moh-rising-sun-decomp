// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
static float Clamp0to255(const float &value) {
    if (value > 255.0f) {
        return 255.0f;
    }
    if (!(value >= 0.0f)) {
        return 0.0f;
    }
    return value;
}
