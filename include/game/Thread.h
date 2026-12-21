#ifndef GAME_THREAD_H
#define GAME_THREAD_H
// AI-assisted GR8E69 reconstruction. See docs/GameLoop.md.
#include "profile.h"
#include <deque>

// The STL queue adapter, whose header this tree does not carry; the symbol table shows its template
// arguments and that its destructor is out of line.
namespace _STL {
template <class T, class Sequence = deque<T> > class queue {
  public:
    bool empty() const { return c.empty(); }
    T &front() { return c.front(); }
    void push(const T &x) { c.push_back(x); }
    void pop() { c.pop_front(); }
    ~queue();

  protected:
    Sequence c;
};
}

class Thread;
class ThreadJob {
  public:
    void Init(void (*)(ThreadJob &), void (*)(ThreadJob &), void (*)(ThreadJob &), Thread *, void *, int);
    void Reset();
    void (*run)(ThreadJob &);    // +0x00
    void (*begin)(ThreadJob &);  // +0x04
    void (*end)(ThreadJob &);    // +0x08
    Thread *thread;              // +0x0c
    void *data;                  // +0x10
    int id;                      // +0x14
    int priority;                // +0x18
    int aborted;                 // +0x1c
};

class Thread {
  public:
    Thread();
    ~Thread();
    int Init(int, int);
    int DeInit();
    void SetName(const char *label) { name = label; }
    int Add(void (*)(ThreadJob &), void *, int, void (*)(ThreadJob &), void (*)(ThreadJob &));
    void AbortAll();
    int HasJobs();
    static void *ThreadCallback(void *);
    ThreadJob *PopPending();
    ThreadJob *PopFree();
    void PushFree(ThreadJob *);
    void PushPending(ThreadJob *);
    void Reset();
    unsigned char mutex[28];
    unsigned char thread[820 - 28];      // +0x1c; an OSThread and what follows it.
    const char *name;                    // +0x334, set by MohGame::Init.
    char *stack;                         // +0x338
    char *stackEnd;                      // +0x33c
    ThreadJob *jobs;                     // +0x340
    ThreadJob *currentJob;               // +0x344
    _STL::queue<ThreadJob *> pending;    // +0x348
    _STL::queue<ThreadJob *> free;       // +0x378
    int jobCount;                        // +0x3a8
    int stackSize;                       // +0x3ac
    int initialized;                     // +0x3b0
    int exiting;                         // +0x3b4
};
#endif
