// AI-assisted reconstruction from GR8E69: links the search node pool into its free list. Only SearchNode.cpp uses it, and
// the original probably defined it there. The free list is that file's static, so include this after declaring it.
#ifndef GAME_SEARCH_NODE_POOL_H
#define GAME_SEARCH_NODE_POOL_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
class CAreaSearchNodePoolInit {
  public:
    // Init follows its first caller, so the constructor calls it out of line.
    CAreaSearchNodePoolInit(CAreaSearchNode *pool, int count) : pool(pool), count(count) { Init(); }
    void Init() {
        CAreaSearchNode *list = 0;
        for (int i = 0; i < count; i++) {
            pool[i].freeLink = list;
            pool[i].pathNode = 0;
            pool[i].open = 0;
            list = &pool[i];
        }
        s_rsnAreaAStarSearchNodeFreeList = list;
    }
    CAreaSearchNode *pool;
    int count;
};

#endif
