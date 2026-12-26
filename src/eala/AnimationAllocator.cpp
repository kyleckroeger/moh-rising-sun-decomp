// AI-assisted reconstruction of source/Character/AnimationAllocator.cpp; see docs/research/animation-allocator.md.
#include "profile.h"
#include <map>
#include "DwiNew.h"
#include "CharacterTask.h"
#include "EAGLAnim/AnimCore.h"
#include "EAGLAnim/Initializer.h"

extern "C" void *MEM_allocalign(const char *, int, int, int, int);
extern "C" void MEM_free(void *);
extern "C" void DWI_free(void *);

struct AnimationBlock {
    enum { Allocated = 0x80000000u, SizeMask = 0x3fffffffu };
    unsigned int flagsAndSize;
    AnimationBlock *previous;
    AnimationBlock *next;
    unsigned int unknown_0c;

    unsigned int Size() const { return flagsAndSize & SizeMask; }
    void SetSize(unsigned int size) { flagsAndSize = (flagsAndSize & Allocated) | size; }
    void SetFree() { flagsAndSize &= SizeMask; }
    char *End() { return (char *)this + Size(); }
    void SetFooter() { *(AnimationBlock **)(End() - 4) = this; }
    bool Adjacent(AnimationBlock *other) {
        if (End() == (char *)other)
            return true;
        bool adjacent = other->End() == (char *)this;
        return adjacent;
    }
};

namespace {
class Pool : public EALA::Resource {
  public:
    static EALA::Resource::Pointer<Pool> Create(unsigned int bytes);
    Pool(unsigned int bytes);
    virtual ~Pool();
    void Reset();
    void *Alloc(unsigned int size);
    bool Contains(void *ptr) const;
    void Free(void *ptr);

  private:
    char *start;               // +0x08
    unsigned int capacity;     // +0x0c
    AnimationBlock *head;      // +0x10; the free list.
    unsigned int unknown_14;
    unsigned int unknown_18;
    unsigned int unknown_1c;
    unsigned int requested;    // +0x20
    unsigned int unknown_24;
    unsigned int generation;   // +0x28; counts resets.
};

EALA::Character::Animation::Allocator *g_pAllocator = 0;
} // namespace

EALA::Resource::Pointer<Pool> Pool::Create(unsigned int bytes) {
    return new ("source/Character/AnimationAllocator.cpp:148") Pool(bytes);
}

Pool::Pool(unsigned int bytes) : unknown_14(0), unknown_18(0), unknown_1c(0), requested(bytes), unknown_24(0) {
    static const char name[] = "Animation Memory Pool";
    start = (char *)MEM_allocalign(name, bytes, 64, 16, 0);
    capacity = bytes;
    Reset();
    generation = 0;
}

Pool::~Pool() { MEM_free(start); }

void Pool::Reset() {
    head = (AnimationBlock *)start;
    head->SetSize(capacity);
    head->SetFree();
    head->previous = 0;
    head->next = 0;
    *(AnimationBlock **)(start + capacity - 4) = (AnimationBlock *)start;
    ++generation;
}

void *Pool::Alloc(unsigned int size) {
    size += sizeof(AnimationBlock) + sizeof(AnimationBlock *);
    unsigned int remainder = size & 15;
    if (remainder)
        size += 16 - remainder;
    for (AnimationBlock *p = head; p; p = p->next) {
        if (p->Size() < size)
            continue;
        unsigned int spare = p->Size() - size;
        if (spare >= 32) {
            char *cursor = (char *)p + spare;
            AnimationBlock *block = (AnimationBlock *)cursor;
            block->SetSize(size);
            block->flagsAndSize |= AnimationBlock::Allocated;
            // Step to the end of the new block; the footer before it points back to the header.
            cursor += size;
            ((AnimationBlock **)cursor)[-1] = block;
            p->SetSize(p->Size() - size);
            *(AnimationBlock **)((char *)block - 4) = p;
            return block + 1;
        }
        if (p->previous)
            p->previous->next = p->next;
        if (p->next)
            p->next->previous = p->previous;
        if (head == p)
            head = p->next;
        p->flagsAndSize |= AnimationBlock::Allocated;
        return p + 1;
    }
    return 0;
}

bool Pool::Contains(void *ptr) const {
    if (ptr < start || ptr > start + capacity)
        return false;
    return true;
}

void Pool::Free(void *ptr) {
    if (!Contains(ptr))
        return;

    AnimationBlock *block = (AnimationBlock *)ptr;
    --block;
    block->SetFree();
    AnimationBlock *cursor = block;
    while ((char *)cursor > start) {
        AnimationBlock *before = *(AnimationBlock **)((char *)cursor - 4);
        if (!(before->flagsAndSize & AnimationBlock::Allocated)) {
            block->previous = before;
            block->next = before->next;
            if (before->next)
                before->next->previous = block;
            before->next = block;
            break;
        }
        cursor = before;
    }
    if ((char *)cursor == start) {
        if (head)
            head->previous = block;
        block->previous = 0;
        block->next = head;
        head = block;
    }
    while (block->previous) {
        if (!block->previous->Adjacent(block))
            break;
        block->previous->SetSize(block->previous->Size() + block->Size());
        block->previous->next = block->next;
        if (block->next)
            block->next->previous = block->previous;
        block = block->previous;
        block->SetFooter();
    }
    while (block->next) {
        if (!block->Adjacent(block->next))
            break;
        block->SetSize(block->Size() + block->next->Size());
        if (block->next->next)
            block->next->next->previous = block;
        block->next = block->next->next;
        block->SetFooter();
    }
}

inline EAGLAnim::MemoryPoolManager::~MemoryPoolManager() {}

namespace EALA {
namespace Character {

class Animation::Allocator : public EAGLAnim::MemoryPoolManager {
  public:
    Allocator();
    virtual ~Allocator() {}
    virtual void InitAux(unsigned int);
    virtual void CleanupAux();
    virtual unsigned int GetMemoryPoolUsageAux();
    virtual unsigned int GetFreePoolSizeAux();
    virtual void *NewBlockAux(unsigned int size);
    virtual void DeleteBlockAux(void *ptr);
    virtual void *NewBlockByIdxAux(unsigned short index);
    virtual void DeleteBlockByIdxAux(unsigned short index, void *ptr);
    virtual void ResetPoolAux();
    void Reset();

    Resource::Pointer<Pool> primary;
    Resource::Pointer<Pool> secondary;
    int overflow;
    int resetting;
};

namespace {
    // Pool sizes used by the GR8E69 constructor.
    const unsigned int primaryBytes = 112 * 1024;
    const unsigned int secondaryBytes = 32 * 1024;
}

Animation::Allocator::Allocator() : overflow(0), resetting(0) {
    EAGLAnim::Initializer::InitInternal(8, true);
    gMemoryManager = this;
    primary = Pool::Create(primaryBytes);
    secondary = Pool::Create(secondaryBytes);
}

void Animation::Allocator::InitAux(unsigned int) {}
void Animation::Allocator::CleanupAux() {}
unsigned int Animation::Allocator::GetMemoryPoolUsageAux() { return 0; }
unsigned int Animation::Allocator::GetFreePoolSizeAux() { return 0; }

void *Animation::Allocator::NewBlockAux(unsigned int size) {
    void *block = primary->Alloc(size);
    if (!block) {
        overflow = 1;
        block = secondary->Alloc(size);
        if (!block) {
            static const char name[] = "AnimationAllocator Overflow";
            block = DWI_alloc(name, size, 0);
        }
    }
    return block;
}

void Animation::Allocator::DeleteBlockAux(void *ptr) {
    bool first = primary->Contains(ptr);
    bool second = secondary->Contains(ptr);
    if (first || second) {
        if (!resetting) {
            if (first)
                primary->Free(ptr);
            if (second)
                secondary->Free(ptr);
        }
    } else {
        DWI_free(ptr);
    }
}

void *Animation::Allocator::NewBlockByIdxAux(unsigned short index) {
    return NewBlockAux(gFreeListSize[index]);
}

void Animation::Allocator::DeleteBlockByIdxAux(unsigned short, void *ptr) {
    DeleteBlockAux(ptr);
}

void Animation::Allocator::ResetPoolAux() {}

void Animation::Allocator::Reset() {
    primary->Reset();
    secondary->Reset();
    overflow = 0;
    resetting = 0;
}

void Animation::Init() {
    static Allocator a;
    g_pAllocator = &a;
}

void Animation::Update() {
    if (g_pAllocator->overflow) {
        g_pAllocator->resetting = 1;
        DecacheAll();
        g_pAllocator->Reset();
        EncacheAll();
    }
}

} // namespace Character
} // namespace EALA
