// AI-assisted GR8E69 reconstruction.
// Float instances used by mesh_basis.cpp and AnimationBank.cpp.
template <class T> T max(T a, T b) {
    if (a >= b) return a;
    return b;
}

template <class T> T min(T a, T b) {
    if (a <= b) return a;
    return b;
}

template float max(float, float);
template float min(float, float);
