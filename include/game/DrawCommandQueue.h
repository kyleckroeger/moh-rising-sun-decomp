#ifndef GAME_DRAW_COMMAND_QUEUE_H
#define GAME_DRAW_COMMAND_QUEUE_H
// The priority queue behind each render bin. The heap instances over DrawCommandData show a vector and STLport's less;
// the class name and its methods follow the standard priority_queue.
#include "profile.h"
#include <vector>
#include <algorithm>
#include "AlgorithmTypes.h"

template <class T, class Compare> class PriorityQueue {
  public:
    bool empty() const { return c.empty(); }
    unsigned int size() const { return c.size(); }
    void push(const T &command) {
        c.push_back(command);
        _STL::push_heap(c.begin(), c.end(), comp);
    }
    void pop() {
        _STL::pop_heap(c.begin(), c.end(), comp);
        c.pop_back();
    }
    const T &top() const { return c.front(); }

    _STL::vector<T> c;
    Compare comp;
};
typedef PriorityQueue<DrawCommandData, _STL::less<DrawCommandData> > DrawCommandQueue;
#endif
