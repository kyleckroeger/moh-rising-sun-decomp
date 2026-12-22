// Scoped view from compartment_cull.cpp. See docs/Rendering.md.
#ifndef GAME_ACTIVE_LIGHT_INDICES_H
#define GAME_ACTIVE_LIGHT_INDICES_H
class CActiveLightIndices {
  public:
    int index[4];
    void SetLightIndex(int, int);
    void Clear() {
        index[0] = -1;
        index[1] = -1;
        index[2] = -1;
        index[3] = -1;
    }
};
#endif
