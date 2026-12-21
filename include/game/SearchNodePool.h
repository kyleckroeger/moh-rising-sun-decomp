// GR8E69 search node pool shared by the startup and search fragments.
#ifndef GAME_SEARCH_NODE_POOL_H
#define GAME_SEARCH_NODE_POOL_H
class CAreaSearchNode;
class CAreaSearchNodePoolInit {
  public:
    CAreaSearchNodePoolInit(CAreaSearchNode *pool, int count) : pool(pool), count(count) {}
    void Init();
    CAreaSearchNode *pool;
    int count;
};

#endif
