// AI-assisted GR8E69 reconstruction; private FEObject.cpp helper.
// See docs/research/feng-packages.md.
static bool Close(float a, float b, float tolerance) {
    bool close = false;
    if (!(a + tolerance < b)) close = a - tolerance <= b;
    return close;
}
