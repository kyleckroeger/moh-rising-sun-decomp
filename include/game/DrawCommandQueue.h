#ifndef GAME_DRAW_COMMAND_QUEUE_H
#define GAME_DRAW_COMMAND_QUEUE_H
// The priority queue behind each render bin. The heap instances over DrawCommandData show a vector and STLport's less;
// the class name and its methods follow the standard priority_queue. Read this before DrawContext.h.
#include "profile.h"
#include <vector>
#include <algorithm>
#include "AlgorithmTypes.h"

class DrawCommandQueue {
  public:
    bool empty() const { return c.empty(); }
    unsigned int size() const { return c.size(); }
    void push(const DrawCommandData &command) {
        c.push_back(command);
        _STL::push_heap(c.begin(), c.end(), comp);
    }
    void pop() {
        _STL::pop_heap(c.begin(), c.end(), comp);
        c.pop_back();
    }
    const DrawCommandData &top() const { return c.front(); }

    _STL::vector<DrawCommandData> c;
    _STL::less<DrawCommandData> comp;
};
#endif
