// Shared area search view from the flood and bot code. See docs/Behaviors.md.
#ifndef GAME_AI_FLOOD_SEARCH_H
#define GAME_AI_FLOOD_SEARCH_H

class CFloodSearch {
public:
    void AddArea(short area);
    short RemoveArea();
    void AddConnectedAreas(short area);
    void ExpandList();
    void BeginSearch(short area, float radius);
    int GetNextArea(short &area);

    short list[32];
    int head;
    int tail;
    int expanded;
    int pending;
    int total;
    unsigned int visited[16];
    float radiusSquared;
    int limit;
};
extern CFloodSearch g_FSearch;

#endif
