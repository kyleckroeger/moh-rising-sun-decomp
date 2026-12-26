// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Part of the original AnimObjFactory.cpp; member names are descriptive.
namespace EAGL {
class DynamicLoader {
  public:
    void Release();
};
}
struct AnimObjectFactoryBlock {
    EAGL::DynamicLoader **entries; // +0x00
    int value04;                   // +0x04
    int count;                     // +0x08
    int Size() const { return count; }
    EAGL::DynamicLoader *Back() const { unsigned int offset = count * 4 - 4; return *(EAGL::DynamicLoader **)((char *)entries + offset); }
    void Shrink() { count--; }
};
class CAnimObjectFactory {
  public:
    void AddDynamicLoaderToRelease(EAGL::DynamicLoader *);
    void ReleaseDynamicLoaders();
    unsigned char unknown_0[0x90];
    AnimObjectFactoryBlock block; // +0x90
};

void CAnimObjectFactory::AddDynamicLoaderToRelease(EAGL::DynamicLoader *loader) {
    block.entries[block.count++] = loader;
}

void CAnimObjectFactory::ReleaseDynamicLoaders() {
    while (block.Size()) {
        EAGL::DynamicLoader *l = block.Back();
        block.Shrink();
        l->Release();
    }
}
